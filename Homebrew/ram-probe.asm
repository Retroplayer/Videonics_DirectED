; EM-1 tape-loader proof of execution, NASM flat binary.
bits 16
org 0
times 100h db 0          ; loader workspace
start:
    cli
    mov ax, cs
    mov ds, ax
    mov di, marker
repeat:
    mov byte [di], 55h
    mov byte [di], 0AAh
    jmp short repeat
times 200h-($-$$) db 0
marker: db 0
times 400h-($-$$) db 0
