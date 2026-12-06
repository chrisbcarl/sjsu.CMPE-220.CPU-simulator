// gcc test/recursion/recursion.c -o bin/recursion && bin/recursion
#include <stdlib.h>

int count(int n) {
    if (n == 0) return 0;
    return count(n - 1);
}

int main() {
    exit(count(3));  // count down from 3, should exit 0
}
