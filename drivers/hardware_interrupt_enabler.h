#ifndef INCLUDE_HARDWARE_INTERRUPT_ENABLER_H
#define INCLUDE_HARDWARE_INTERRUPT_ENABLER_H

/* sti: let the CPU accept hardware interrupts */
void enable_hardware_interrupts(void);

/* cli: stop the CPU accepting hardware interrupts */
void disable_hardware_interrupts(void);

#endif /* INCLUDE_HARDWARE_INTERRUPT_ENABLER_H */
