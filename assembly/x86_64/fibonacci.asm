section .data
    newline db 10
    count dq 20

section .bss
    buffer resb 21

section .text
    global _start

_start:
    mov rcx, [count]
    test rcx, rcx
    jz .exit

    xor r12, r12
    mov r13, 1
    mov r14, rcx

.loop:
    mov rdi, r12
    call print_number

    mov rax, 1
    mov rdi, 1
    mov rsi, newline
    mov rdx, 1
    syscall

    mov rax, r12
    add rax, r13
    mov r12, r13
    mov r13, rax

    dec r14
    jnz .loop

.exit:
    mov rax, 60
    xor rdi, rdi
    syscall

print_number:
    mov rax, rdi
    lea rsi, [buffer + 20]
    mov byte [rsi], 0
    mov rcx, 10

    test rax, rax
    jnz .convert
    dec rsi
    mov byte [rsi], '0'
    jmp .print

.convert:
    test rax, rax
    jz .print
    xor rdx, rdx
    div rcx
    add dl, '0'
    dec rsi
    mov [rsi], dl
    jmp .convert

.print:
    lea rdx, [buffer + 20]
    sub rdx, rsi
    mov rax, 1
    mov rdi, 1
    syscall
    ret
