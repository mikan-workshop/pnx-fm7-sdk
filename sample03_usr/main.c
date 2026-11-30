
#include "fm7.h"

void usr_main(uint8_t type, uint16_t addr) {
    if (type == 2) {
        /* 整数型: addr+2 .. addr+3 に 16ビット符号付き整数 (ビッグエンディアン) */
        int16_t *val_ptr = (int16_t *)(addr + 2);
        *val_ptr = (int16_t)(*val_ptr * 2);
    } else if (type == 3) {
        /* 文字列型: addr が直接 3バイト文字列ディスクリプタを指す */
        fbasic_str_t *s_desc = (fbasic_str_t *)addr;
        if (s_desc->len > 0) {
            static const char *msg = "USR STRING OK!";
            uint8_t *dst = (uint8_t *)s_desc->addr;
            uint8_t i = 0;

            while (i < s_desc->len && msg[i] != '\0') {
                dst[i] = (uint8_t)msg[i];
                i++;
            }
        }
    }
}
