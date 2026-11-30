
#include "fm7.h"

/* F-BASIC との共有ワークメモリ (&H6F00〜) */
#define SHARED_IN_A   MMIO16(0x6F00)
#define SHARED_IN_B   MMIO16(0x6F02)
#define SHARED_OUT    MMIO16(0x6F04)

int main(void) {
    uint16_t a = SHARED_IN_A;
    uint16_t b = SHARED_IN_B;
    uint16_t sum = a + b;
    printf("a=&H%x, b=&H%x, sum=&H%x\n", a, b, sum);

    SHARED_OUT = sum;
    return 0;
}
