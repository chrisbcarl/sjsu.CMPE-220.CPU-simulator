// gcc test/simple/simple.c -o bin/simple && bin/simple
#include <stdint.h>

int main() {
    #pragma GCC diagnostic ignored "-Wunused-but-set-variable"
    uint32_t a;
    uint32_t b = 0xBEEF;
    uint32_t c = 0xDEAD0000;
    a = b + c;
    return 0;
}
