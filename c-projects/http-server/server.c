#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <signal.h>
#include <fcntl.h>

#define BUFFER_SIZE  8192
#define DEFAULT_PORT 8080
#define PUBLIC_DIR   "./public"

static const char *get_content_type(const char *path) {
    const char *ext = strrchr(path, '.');
    if (!ext) return "application/octet-stream";
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) return "text/html";
    if (strcmp(ext, ".css") == 0)  return "text/css";
    if (strcmp(ext, ".js") == 0)   return "application/javascript";
    if (strcmp(ext, ".json") == 0) return "application/json";
    if (strcmp(ext, ".png") == 0)  return "image/png";
    if (strcmp(ext, ".jpg") == 0 || strcmp(ext, ".jpeg") == 0) return "image/jpeg";
    if (strcmp(ext, ".gif") == 0)  return "image/gif";
    if (strcmp(ext, ".svg") == 0)  return "image/svg+xml";
    if (strcmp(ext, ".txt") == 0)  return "text/plain";
    if (strcmp(ext, ".ico") == 0)  return "image/x-icon";
    return "application/octet-stream";
}

static void send_response(int client_fd, int status, const char *status_text,
                           const char *content_type, const char *body, size_t body_len) {
    char header[512];
    int header_len = snprintf(header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Connection: close\r\n"
        "\r\n",
        status, status_text, content_type, body_len);

    write(client_fd, header, header_len);
    if (body && body_len > 0)
        write(client_fd, body, body_len);
}

static void send_error(int client_fd, int status, const char *status_text) {
    char body[256];
    int body_len = snprintf(body, sizeof(body),
        "<html><body><h1>%d %s</h1></body></html>", status, status_text);
    send_response(client_fd, status, status_text, "text/html", body, body_len);
}

static void serve_file(int client_fd, const char *uri) {
    char path[1024];

    if (strstr(uri, "..")) {
        send_error(client_fd, 403, "Forbidden");
        return;
    }

    if (strcmp(uri, "/") == 0)
        snprintf(path, sizeof(path), "%s/index.html", PUBLIC_DIR);
    else
        snprintf(path, sizeof(path), "%s%s", PUBLIC_DIR, uri);

    struct stat st;
    if (stat(path, &st) < 0 || S_ISDIR(st.st_mode)) {
        send_error(client_fd, 404, "Not Found");
        return;
    }

    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        send_error(client_fd, 500, "Internal Server Error");
        return;
    }

    char *body = malloc(st.st_size);
    if (!body) {
        close(fd);
        send_error(client_fd, 500, "Internal Server Error");
        return;
    }

    ssize_t total = 0;
    while (total < st.st_size) {
        ssize_t n = read(fd, body + total, st.st_size - total);
        if (n <= 0) break;
        total += n;
    }
    close(fd);

    send_response(client_fd, 200, "OK", get_content_type(path), body, total);
    free(body);
}

static int parse_request(const char *buf, char *method, size_t method_sz,
                          char *uri, size_t uri_sz) {
    const char *space1 = strchr(buf, ' ');
    if (!space1) return -1;

    size_t mlen = space1 - buf;
    if (mlen >= method_sz) return -1;
    memcpy(method, buf, mlen);
    method[mlen] = '\0';

    const char *uri_start = space1 + 1;
    const char *space2 = strchr(uri_start, ' ');
    if (!space2) return -1;

    size_t ulen = space2 - uri_start;
    if (ulen >= uri_sz) return -1;
    memcpy(uri, uri_start, ulen);
    uri[ulen] = '\0';

    return 0;
}

static void handle_client(int client_fd) {
    char buf[BUFFER_SIZE];
    ssize_t n = read(client_fd, buf, sizeof(buf) - 1);
    if (n <= 0) {
        close(client_fd);
        return;
    }
    buf[n] = '\0';

    char method[16], uri[512];
    if (parse_request(buf, method, sizeof(method), uri, sizeof(uri)) < 0) {
        send_error(client_fd, 400, "Bad Request");
        close(client_fd);
        return;
    }

    if (strcmp(method, "GET") != 0) {
        send_error(client_fd, 405, "Method Not Allowed");
        close(client_fd);
        return;
    }

    serve_file(client_fd, uri);
    close(client_fd);
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1)
        port = atoi(argv[1]);

    signal(SIGCHLD, SIG_IGN);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        return 1;
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_addr.s_addr = INADDR_ANY,
        .sin_port = htons(port)
    };

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 128) < 0) {
        perror("listen");
        close(server_fd);
        return 1;
    }

    fprintf(stderr, "Listening on port %d\n", port);

    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
        if (client_fd < 0)
            continue;

        pid_t pid = fork();
        if (pid < 0) {
            close(client_fd);
            continue;
        }

        if (pid == 0) {
            close(server_fd);
            handle_client(client_fd);
            _exit(0);
        }

        close(client_fd);
    }

    close(server_fd);
    return 0;
}
