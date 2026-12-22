.intel_syntax noprefix
.code16
.text
.org 0x100
start:
    cld
    sti
    call em1_display_base
    mov cx, 0x2d30
    xor ax, ax
    rep stosb
    # Two horizontal bars bracket the eight key-byte indicators.
    mov di, 48*82+8
    call draw_bar
    mov di, 48*141+8
    call draw_bar
wait_key:
    call em1_key_peek
    jz wait_key
    call em1_key_read
    mov bl, al
    mov di, 48*96+8
    mov dx, 32
row:
    mov bh, bl
    mov cx, 8
cell:
    shl bh, 1
    sbb al, al
    stosb
    stosb
    stosb
    xor al, al
    stosb
    loop cell
    add di, 16
    dec dx
    jnz row
    jmp wait_key
draw_bar:
    mov cx, 32
    mov al, 0xff
    rep stosb
    ret
.include "em1-drivers.inc"
.org 1024
