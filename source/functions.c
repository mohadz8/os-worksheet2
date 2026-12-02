#include "source/functions.h"

/* No C library here: these use only plain C operators. */

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int max_of_three(int a, int b, int c)
{
    int max = a;
    if (b > max) {
        max = b;
    }
    if (c > max) {
        max = c;
    }
    return max;
}

unsigned int factorial(unsigned int n)
{
    unsigned int result = 1;
    unsigned int i;

    if (n > 12) {               /* 13! = 6227020800 is bigger than 2^32 - 1 */
        return 0;               /* 0 is never a real factorial, so it signals "too big" */
    }
    for (i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}
