; Generic interrupt handler
;
; The CPU jumps to interrupt_handler_N for interrupt N. Every handler pushes the same layout
; (error code, interrupt number) and jumps to common_interrupt_handler, which saves the
; registers and calls the C function interrupt_handler.

extern interrupt_handler

; For interrupts where the CPU does NOT push an error code: push a 0 so the stack looks the same
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push    dword 0                     ; fake error code
    push    dword %1                    ; the interrupt number
    jmp     common_interrupt_handler
%endmacro

; For interrupts where the CPU already pushed an error code (e.g. 8, 10-14, 17)
%macro error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push    dword %1                    ; the interrupt number
    jmp     common_interrupt_handler
%endmacro

section .text

common_interrupt_handler:
    ; save the registers (they become struct cpu_state)
    push    eax
    push    ebx
    push    ecx
    push    edx
    push    ebp
    push    esi
    push    edi

    ; call the C function
    call    interrupt_handler

    ; restore the registers, in reverse order
    pop     edi
    pop     esi
    pop     ebp
    pop     edx
    pop     ecx
    pop     ebx
    pop     eax

    ; remove the interrupt number and error code
    add     esp, 8

    ; return to the interrupted code: iret also restores eflags and cs (ret would not)
    iret

no_error_code_interrupt_handler 33      ; interrupt 33 = IRQ1 = keyboard
