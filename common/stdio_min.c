
#include "fm7.h"
#include <stdarg.h>

#if defined(FM7_LIB_MINIMAL)

/* コア書式エンジン: 整数 (%d, %u, %x, %X) と文字・文字列 (%c, %s) のみ対応 */
static int mini_vsnprintf(char *out, size_t size, const char *fmt, va_list ap) {
    size_t pos = 0;

    #define EMIT_CH(ch) do { \
        if (out && size > 0 && pos + 1 < size) { \
            out[pos] = (ch); \
        } \
        pos++; \
    } while (0)

    while (*fmt) {
        if (*fmt != '%') {
            EMIT_CH(*fmt++);
            continue;
        }
        fmt++; /* '%' をスキップ */

        if (*fmt == '%') {
            EMIT_CH('%');
            fmt++;
            continue;
        }

        /* ゼロ埋め・フィールド幅指定の解析 (例: %04X, %4d) */
        char pad = ' ';
        if (*fmt == '0') {
            pad = '0';
            fmt++;
        }
        int width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        /* 長さ修飾子 'l' は 16bit 環境では読み飛ばし許容 */
        if (*fmt == 'l') {
            fmt++;
        }

        char spec = *fmt ? *fmt++ : '\0';
        if (spec == 'c') {
            char c = (char)va_arg(ap, int);
            for (int i = 1; i < width; i++) {
                EMIT_CH(' ');
            }
            EMIT_CH(c);
        } else if (spec == 's') {
            const char *s = va_arg(ap, const char *);
            if (!s) {
                s = "(null)";
            }
            int len = 0;
            while (s[len]) {
                len++;
            }
            for (int i = len; i < width; i++) {
                EMIT_CH(' ');
            }
            while (*s) {
                EMIT_CH(*s++);
            }
        } else if (spec == 'd' || spec == 'i' || spec == 'u' || spec == 'x' || spec == 'X') {
            uint16_t uval = 0;
            int is_neg = 0;
            uint16_t base = (spec == 'x' || spec == 'X') ? 16 : 10;
            const char *digits = (spec == 'X') ? "0123456789ABCDEF" : "0123456789abcdef";

            if (spec == 'd' || spec == 'i') {
                int val = va_arg(ap, int);
                if (val < 0) {
                    is_neg = 1;
                    uval = (uint16_t)(-(val + 1)) + 1;
                } else {
                    uval = (uint16_t)val;
                }
            } else {
                uval = (uint16_t)va_arg(ap, unsigned int);
            }

            char tmp[8];
            int idx = 0;
            if (uval == 0) {
                tmp[idx++] = '0';
            } else {
                while (uval > 0 && idx < (int)sizeof(tmp)) {
                    tmp[idx++] = digits[uval % base];
                    uval /= base;
                }
            }

            int total_len = idx + (is_neg ? 1 : 0);
            if (is_neg && pad == '0') {
                EMIT_CH('-');
            }
            for (int i = total_len; i < width; i++) {
                EMIT_CH(pad);
            }
            if (is_neg && pad != '0') {
                EMIT_CH('-');
            }
            while (idx > 0) {
                EMIT_CH(tmp[--idx]);
            }
        } else if (spec != '\0') {
            EMIT_CH('%');
            EMIT_CH(spec);
        }
    }

    if (out && size > 0) {
        out[(pos < size) ? pos : (size - 1)] = '\0';
    }

    #undef EMIT_CH
    return (int)pos;
}

int snprintf(char *buf, size_t size, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = mini_vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return ret;
}

int printf(const char *fmt, ...) {
    char buf[128];
    va_list ap;
    va_start(ap, fmt);
    int ret = mini_vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    fm7_puts(buf);
    return ret;
}

#endif /* FM7_LIB_MINIMAL */
