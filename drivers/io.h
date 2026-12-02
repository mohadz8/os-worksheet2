#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/* Port I/O wrappers, defined in drivers/io.s */

/* outb: send the byte data to the I/O port port. */
void outb(unsigned short port, unsigned char data);

/* outw: send the 16-bit value data to the I/O port port (used by shutdown). */
void outw(unsigned short port, unsigned short data);

/* inb: read a byte from the I/O port port. */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
