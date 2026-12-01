/*
Intentionally recursive fibonacci.

gcc test/fibonacci/fibonacci.c -o bin/fibonacci && bin/fibonacci

Updates:
    2026-11-23 - Chris Carl - fibonacci.c - intentionally recursive fibonacci
*/
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>

uint32_t fib(uint32_t n) {
    /*
    Fibonacci is a set of numbers F which follows:
    $$
    F_n = \begin{cases}
        F_{n - 1} + F_{n - 2}   & n > 1 \\
        1                       & n = 1 \\
        0                       & n = 0 \\
    \end{cases} \\
    F = \{0, 1, 1, 2, 3, 5, 8, 13, \cdots \}
    $$
    */
    if (n == 0) return 0;
    if (n == 1) return 1;
    return fib(n - 1) + fib(n - 2);
}

const uint32_t N = 7;

int main(int argc, char** argv) {
    uint32_t F_n = fib(N);
    printf("%u\n", F_n);
    return EXIT_SUCCESS;
}