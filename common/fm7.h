
#ifndef FM7_H
#define FM7_H

#include <stdint.h>

#if defined(FM7_LIB_MINIMAL)
    /* 最小ランタイムモデル（標準 libc なし）: 最小限の自作関数プロトタイプ宣言 */
    #include <stddef.h>
    void *memcpy(void *dest, const void *src, size_t n);
    void *memset(void *s, int c, size_t n);
    int snprintf(char *buf, size_t size, const char *fmt, ...);
    int printf(const char *fmt, ...);
#elif defined(FM7_LIB_PICOLIBC)
    /* picolibc モデル（今後対応予定） */
    #include <stdio.h>
    #include <stdlib.h>
    #include <string.h>
#endif

/* F-BASIC 文字列ディスクリプタ（3バイト・\0 終端なし） */
typedef struct __attribute__((packed)) {
    uint8_t  len;   /* 文字列長 (0〜255) */
    uint16_t addr;  /* 文字列実体アドレス (ビッグエンディアン) */
} fbasic_str_t;

/* 共有メモリ I/O 用ヘルパマクロ */
#define MMIO8(addr)  (*(volatile uint8_t  *)(uint16_t)(addr))
#define MMIO16(addr) (*(volatile uint16_t *)(uint16_t)(addr))

/* サブシステム BIOS 画面文字列出力ラッパー */
void fm7_puts(const char *str);

#endif /* FM7_H */
