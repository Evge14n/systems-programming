#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>

#define MAX_LINE  1024
#define MAX_ARGS  64
#define PROMPT    "$ "

static int parse_args(char *line, char **args) {
    int count = 0;
    char *tok = strtok(line, " \t\n");
    while (tok && count < MAX_ARGS - 1) {
        args[count++] = tok;
        tok = strtok(NULL, " \t\n");
    }
    args[count] = NULL;
    return count;
}

static int handle_redirect(char **args, int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(args[i], ">") == 0 && i + 1 < count) {
            int fd = open(args[i + 1], O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd < 0) { perror("open"); return -1; }
            dup2(fd, STDOUT_FILENO);
            close(fd);
            args[i] = NULL;
            return 0;
        }
        if (strcmp(args[i], "<") == 0 && i + 1 < count) {
            int fd = open(args[i + 1], O_RDONLY);
            if (fd < 0) { perror("open"); return -1; }
            dup2(fd, STDIN_FILENO);
            close(fd);
            args[i] = NULL;
            return 0;
        }
    }
    return 0;
}

static int find_pipe(char **args, int count) {
    for (int i = 0; i < count; i++) {
        if (strcmp(args[i], "|") == 0)
            return i;
    }
    return -1;
}

static void exec_piped(char **left, char **right) {
    int pipefd[2];
    if (pipe(pipefd) < 0) {
        perror("pipe");
        return;
    }

    pid_t p1 = fork();
    if (p1 == 0) {
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        execvp(left[0], left);
        perror(left[0]);
        _exit(1);
    }

    pid_t p2 = fork();
    if (p2 == 0) {
        dup2(pipefd[0], STDIN_FILENO);
        close(pipefd[0]);
        close(pipefd[1]);
        execvp(right[0], right);
        perror(right[0]);
        _exit(1);
    }

    close(pipefd[0]);
    close(pipefd[1]);
    waitpid(p1, NULL, 0);
    waitpid(p2, NULL, 0);
}

static void exec_cmd(char **args, int count) {
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        if (handle_redirect(args, count) < 0)
            _exit(1);
        execvp(args[0], args);
        perror(args[0]);
        _exit(1);
    }

    int status;
    waitpid(pid, &status, 0);
}

static int builtin_cd(char **args) {
    const char *dir = args[1] ? args[1] : getenv("HOME");
    if (!dir) {
        fprintf(stderr, "cd: HOME not set\n");
        return 1;
    }
    if (chdir(dir) != 0) {
        perror("cd");
        return 1;
    }
    return 0;
}

static int builtin_pwd(void) {
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd))) {
        printf("%s\n", cwd);
        return 0;
    }
    perror("pwd");
    return 1;
}

static void builtin_help(void) {
    printf("Built-in commands: cd, pwd, help, exit\n");
    printf("Supports: pipes (|), redirection (< >)\n");
}

int main(void) {
    char line[MAX_LINE];
    char *args[MAX_ARGS];

    for (;;) {
        printf("%s", PROMPT);
        fflush(stdout);

        if (!fgets(line, sizeof(line), stdin))
            break;

        int count = parse_args(line, args);
        if (count == 0)
            continue;

        if (strcmp(args[0], "exit") == 0)
            break;

        if (strcmp(args[0], "cd") == 0) {
            builtin_cd(args);
            continue;
        }

        if (strcmp(args[0], "pwd") == 0) {
            builtin_pwd();
            continue;
        }

        if (strcmp(args[0], "help") == 0) {
            builtin_help();
            continue;
        }

        int pipe_pos = find_pipe(args, count);
        if (pipe_pos > 0) {
            args[pipe_pos] = NULL;
            exec_piped(args, &args[pipe_pos + 1]);
        } else {
            exec_cmd(args, count);
        }
    }

    return 0;
}
