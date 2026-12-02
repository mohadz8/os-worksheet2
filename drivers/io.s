; io.s - port I/O. C can't use the in/out instructions, so we wrap them.

global outb                     ; make the functions visible to C
global outw
global inb

section .text

; outb - send a byte to an I/O port
; stack: [esp + 8] the data byte
;        [esp + 4] the I/O port
;        [esp    ] the return address
outb:
    mov al, [esp + 8]           ; the data to send goes in al
    mov dx, [esp + 4]           ; the port number goes in dx
    out dx, al                  ; send al to port dx
    ret

; outw - send a 16-bit word to an I/O port
; stack: [esp + 8] the data word
;        [esp + 4] the I/O port
outw:
    mov ax, [esp + 8]           ; 16-bit data goes in ax
    mov dx, [esp + 4]
    out dx, ax                  ; send ax to port dx
    ret

; inb - read a byte from an I/O port
; stack: [esp + 4] the I/O port
;        [esp    ] the return address
inb:
    mov dx, [esp + 4]           ; the port number goes in dx
    xor eax, eax                ; clear eax so the upper 24 bits of the result are 0
    in  al, dx                  ; read a byte from port dx into al
    ret                         ; C reads the return value from al/eax
