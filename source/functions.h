#ifndef INCLUDE_FUNCTIONS_H
#define INCLUDE_FUNCTIONS_H

/* Task 2: C functions called from loader.asm (and from kmain). */

/* Returns a + b + c (from chapter 3 of the book). */
int sum_of_three(int arg1, int arg2, int arg3);

/* Returns the largest of a, b and c. */
int max_of_three(int a, int b, int c);

/* Returns n! (n factorial). Returns 0 if n > 12 because 13! does not fit in 32 bits. */
unsigned int factorial(unsigned int n);

#endif /* INCLUDE_FUNCTIONS_H */
