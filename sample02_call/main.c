
#include "fm7.h"

void call_main(int16_t *v_ptr, fbasic_str_t *s_desc) {
    /* 1. 整数変数の書き換え (V% = V% + 100) */
    if (v_ptr != (int16_t *)0) {
        *v_ptr += 100;
    }

    /* 2. 文字列のインプレース書き換え (確保済みの len の範囲内) */
    if (s_desc != (fbasic_str_t *)0 && s_desc->len > 0) {
        const char msg[] = "HELLO FROM C!";
        uint8_t *dst = (uint8_t *)s_desc->addr;
        uint8_t i = 0;

        while (i < s_desc->len && msg[i] != '\0') {
            dst[i] = (uint8_t)msg[i];
            i++;
        }
    }
}
