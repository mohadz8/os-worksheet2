global load_idt

section .text

; load_idt - Loads the interrupt descriptor table (IDT).
; stack: [esp + 4] the address of the struct IDT (size + address of the first entry)
;        [esp    ] the return address
load_idt:
    mov eax, [esp + 4]          ; eax = address of our struct IDT
    lidt [eax]                  ; tell the CPU where the IDT is
    ret
