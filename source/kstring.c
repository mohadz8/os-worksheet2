#include "source/kstring.h"

u32int kstrlen(const char *s)
{
    u32int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

s32int kstrcmp(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {            /* walk while both strings match */
        a++;
        b++;
    }
    return (s32int) (u8int) *a - (s32int) (u8int) *b;
}

u32int kstarts_with(const char *s, const char *prefix)
{
    while (*prefix != '\0') {
        if (*s != *prefix) {
            return 0;
        }
        s++;
        prefix++;
    }
    return 1;
}

void kstrcpy(char *dest, const char *src, u32int size)
{
    u32int i = 0;
    if (size == 0) {
        return;
    }
    while (i < size - 1 && src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}
