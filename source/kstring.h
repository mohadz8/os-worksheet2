#ifndef INCLUDE_KSTRING_H
#define INCLUDE_KSTRING_H

#include "drivers/types.h"

/* Our own string functions: there is no C library in the kernel. */

u32int kstrlen(const char *s);

/* Returns 0 if a and b are equal, <0 if a sorts first, >0 if b sorts first. */
s32int kstrcmp(const char *a, const char *b);

/* Returns 1 if s starts with prefix, otherwise 0. */
u32int kstarts_with(const char *s, const char *prefix);

/* Copies src into dest, at most size-1 characters, always '\0'-terminated. */
void kstrcpy(char *dest, const char *src, u32int size);

#endif /* INCLUDE_KSTRING_H */
