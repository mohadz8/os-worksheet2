#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

/* outb: send the byte data to the I/O port port. Defined in drivers/io.s */
void outb(unsigned short port, unsigned char data);

/* inb: read a byte from the I/O port port. Defined in drivers/io.s (needed in part 2) */
unsigned char inb(unsigned short port);

#endif /* INCLUDE_IO_H */
