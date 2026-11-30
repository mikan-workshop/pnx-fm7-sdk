#include <stdint.h>

/* 16ビット左シフト (__ashlhi3) */
uint16_t __ashlhi3(uint16_t a, uint16_t b) {
    while (b != 0) {
        a <<= 1;
        b--;
    }
    return a;
}

/* 16ビット論理右シフト (__lshrhi3) */
uint16_t __lshrhi3(uint16_t a, uint16_t b) {
    while (b != 0) {
        a >>= 1;
        b--;
    }
    return a;
}

/* 16ビット算術右シフト (__ashrhi3) */
int16_t __ashrhi3(int16_t a, uint16_t b) {
    while (b != 0) {
        a >>= 1;
        b--;
    }
    return a;
}

/* 16ビット乗算 (__mulhi3) */
uint16_t __mulhi3(uint16_t a, uint16_t b) {
    uint16_t res = 0;
    while (b != 0) {
        if (b & 1) {
            res += a;
        }
        a <<= 1;
        b >>= 1;
    }
    return res;
}

/* 16ビット符号なし除算 (__udivhi3) - 1ビットシフトのみで実装 */
uint16_t __udivhi3(uint16_t a, uint16_t b) {
    if (b == 0) return 0;
    uint16_t q = 0;
    uint16_t r = 0;
    uint16_t mask = 0x8000U;
    while (mask != 0) {
        r = (uint16_t)((r << 1) | ((a & mask) ? 1U : 0U));
        if (r >= b) {
            r -= b;
            q |= mask;
        }
        mask >>= 1;
    }
    return q;
}

/* 16ビット符号なし剰余 (__umodhi3) - 1ビットシフトのみで実装 */
uint16_t __umodhi3(uint16_t a, uint16_t b) {
    if (b == 0) return 0;
    uint16_t r = 0;
    uint16_t mask = 0x8000U;
    while (mask != 0) {
        r = (uint16_t)((r << 1) | ((a & mask) ? 1U : 0U));
        if (r >= b) {
            r -= b;
        }
        mask >>= 1;
    }
    return r;
}

/* 16ビット符号付き除算 (__divhi3) */
int16_t __divhi3(int16_t a, int16_t b) {
    if (b == 0) return 0;
    uint8_t neg = 0;
    uint16_t ua = (a < 0) ? (neg ^= 1, (uint16_t)(-(uint16_t)a)) : (uint16_t)a;
    uint16_t ub = (b < 0) ? (neg ^= 1, (uint16_t)(-(uint16_t)b)) : (uint16_t)b;
    uint16_t q = __udivhi3(ua, ub);
    return neg ? (int16_t)(-(int16_t)q) : (int16_t)q;
}

/* 16ビット符号付き剰余 (__modhi3) */
int16_t __modhi3(int16_t a, int16_t b) {
    if (b == 0) return 0;
    uint8_t neg = (a < 0) ? 1 : 0;
    uint16_t ua = (a < 0) ? (uint16_t)(-(uint16_t)a) : (uint16_t)a;
    uint16_t ub = (b < 0) ? (uint16_t)(-(uint16_t)b) : (uint16_t)b;
    uint16_t r = __umodhi3(ua, ub);
    return neg ? (int16_t)(-(int16_t)r) : (int16_t)r;
}
