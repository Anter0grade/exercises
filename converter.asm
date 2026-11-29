; nasm -f elf64 converter.asm -o converter.o
; ld converter.o -o converter
; ./converter
section .data
    binary_msg db "binary: "
    binary_len equ $ - binary_msg

    hex_msg db "hexadecimal: "
    hex_len equ $ - hex_msg

    newline db 10

    num dq 42

section .bss
    binary resb 65
    hex resb 17

section .text
    global _start

_start:
      mov rax, [rel num]
      mov rbx, rax

      lea rdi, [rel binary + 64]
      xor r9, r9

binary_loop:
     xor rdx, rdx
     mov r8, 2
     div r8

     add dl, '0'
     dec rdi
     mov [rdi], dl

     inc r9
     test rax, rax
     jnz binary_loop

     ; display bin label
     mov rax, 1
     mov rdi, 1
     mov rsi, binary_msg
     mov rdx, binary_len
     syscall

     ; display bin result
     mov rax, 1
     lea rsi, [rel binary + 64]
     sub rsi, r9
     mov rdx, r9
     mov rdi, 1
     syscall

     ; display newline
     mov rax, 1
     mov rdi, 1
     mov rsi, newline
     mov rdx, 1
     syscall

     ; convert to hex
     mov rax, rbx
     lea rdi, [rel hex + 16]
     mov byte [rdi], 0
     xor r9, r9

hex_loop:
     xor rdx, rdx
     mov r8, 16
     div r8

     cmp dl, 9
     jbe hex_digit

     add dl, 7

hex_digit:
    add dl, '0'
    dec rdi
    mov [rdi], dl

    inc r9
    test rax, rax
    jnz hex_loop

    ; hex label
    mov rax, 1
    mov rdi, 1
    mov rsi, hex_msg
    mov rdx, hex_len
    syscall

    ; display hex result
    mov rax, 1
    lea rsi, [rel hex + 16]
    sub rsi, r9
    mov rdx, r9
    mov rdi, 1
    syscall

    ; display newline
    mov rax, 1
    mov rdi, 1
    mov rsi, newline
    mov rdx, 1
    syscall

    ; exit
    mov rax, 60
    xor rdi, rdi
    syscall

