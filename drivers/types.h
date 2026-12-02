#ifndef INCLUDE_TYPES_H
#define INCLUDE_TYPES_H

/* Fixed-size types. We can't use <stdint.h> because we compile with -nostdinc. */
typedef unsigned int   u32int;
typedef int            s32int;
typedef unsigned short u16int;
typedef short          s16int;
typedef unsigned char  u8int;
typedef char           s8int;

/* Frame buffer colors (from worksheet 2 part 2) */
#define BLACK      0
#define BLUE       1
#define LIGHT_GREY 7

#endif /* INCLUDE_TYPES_H */
