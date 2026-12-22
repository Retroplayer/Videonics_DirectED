# EM-1 NTSC IRMR0010-01, GNU as Intel syntax, 16-bit near calls.
# Returns ES:DI at the displayed bitmap base. Preserves DS, AX and BX.
em1_display_base:
    push ds
    push ax
    push bx
    mov ax, 0x40
    mov ds, ax
    xor bx, bx
    mov bl, byte ptr [0x41]
    shl bx, 5
    mov es, word ptr [bx+0x8c]
    xor di, di
    pop bx
    pop ax
    pop ds
    ret

# ZF set on empty, otherwise AL is the pending byte; leaves it queued.
em1_key_peek:
    mov ah, 1
    int 0x16
    ret

# AL is the next queued byte. Can wait indefinitely if no event arrives.
em1_key_read:
    xor ah, ah
    int 0x16
    ret
