#include "fm7.h"

/*
 * バッファ内容をサブCPU BIOS (0x03: OUTCHR) へ送信する
 *
 * 共有RAM ($FC80-$FCFF: 128バイト) 構造:
 *   bit7: Ready Req (0=コマンド実行要求, 1=キャンセル)
 *         bit6-0: エラーコード
 *   bit7: S (データ継続フラグ: 0=単発完結, 1=継続あり -> 次回以降 $64 CONTINUE コマンド使用)
 *         bit6: 0時割り込み / bit5: インターバルタイマ
 *         bit4: タイマー割り込み / bit3-0: PFキー割り込み
 *   コマンド番号 (0x03: 文字列出力 / 0x64: CONTINUE)
 *   [3-127] コマンドデータ (OUTCHR の場合: 文字数, [4..] 文字列本体)
 *           ※ 本関数は最大 60バイト単位の単発 OUTCHR に分割送信するため S=0 で完結
 */

/* FM-7 サブシステム通信用ハードウェア定義 */
#define SUB_CTRL_REG     MMIO8(0xFD05)
#define SUB_SHARED_RAM   ((volatile uint8_t *)0xFC80)
#define SUB_CMD_OUTCHR   0x03
#define SUB_CMD_CONTINUE 0x64
#define SUB_FLAG_CONT    0x80

/*
 * サブCPU HALT 取得 (公式 SUBHLT 準拠)
 */
/* 将来的には、Z80カードのHALT状態をみてZ80カードからの実行の場合は、HALTを解除しないような対応が必要かもしれない */
static void sub_halt_acquire(void) {
    __asm__ volatile (
        "1:\n\t"
        "lda    0xFD05\n\t"
        "bmi    1b\n\t"
        "orcc   #0x50\n\t"
        "lda    #0x80\n\t"
        "sta    0xFD05\n\t"
        "2:\n\t"
        "lda    0xFD05\n\t"
        "bpl    2b\n\t"
        :
        :
        : "a", "cc", "memory"
    );
}

/*
 * サブCPU HALT 解除 (公式 SUBMOV 準拠)
 */
static void sub_halt_release(void) {
    __asm__ volatile (
        "clra\n\t"
        "sta    0xFD05\n\t"
        "andcc  #0xAF\n\t"
        :
        :
        : "a", "cc", "memory"
    );
    while (SUB_CTRL_REG & 0x80) {
        /* サブCPU がコマンド処理を完了するまで待機 */
    }
}

/*
 * 低レベル画面出力ラッパー: サブCPU BIOS (0x03: OUTCHR / 0x64: CONTINUE)
 * 共有RAM 128バイト ($FC80-$FCFF) をフル活用し、1パケットに入りきらない場合は
 * SUB_SHARED_RAM[1] の bit7 (Sフラグ) と CONTINUE ($64) コマンドで分割転送する。
 */
void fm7_puts(const char *str) {
    if (!str) {
        return;
    }

    /* 改行変換 (\n -> CR+LF) 後の総バイト数を事前計算 */
    uint16_t total_len = 0;
    for (const char *p = str; *p; p++) {
        total_len += (*p == '\n') ? 2 : 1;
    }
    if (total_len == 0) {
        return;
    }

    const char *src = str;
    uint8_t pending_lf = 0;
    uint16_t remaining = total_len;
    uint8_t is_first = 1;

    while (remaining > 0) {
        /* 1パケット目は [3] に文字数が入るため最大 124バイト、2パケット目以降は [3..127] で最大 125バイト */
        uint8_t max_payload = is_first ? 124 : 125;
        uint8_t chunk_len = (remaining > max_payload) ? max_payload : (uint8_t)remaining;
        uint8_t has_more = (remaining > chunk_len) ? 1 : 0;

        sub_halt_acquire();

        SUB_SHARED_RAM[0] = 0x00;
        SUB_SHARED_RAM[1] = has_more ? SUB_FLAG_CONT : 0x00;
        SUB_SHARED_RAM[2] = is_first ? SUB_CMD_OUTCHR : SUB_CMD_CONTINUE;

        uint8_t offset = 3;
        if (is_first) {
            /* 1パケット目の [3] には全体の文字数 (255文字まで) またはチャンク長を設定 */
            SUB_SHARED_RAM[3] = (total_len > 255) ? 255 : (uint8_t)total_len;
            offset = 4;
        }

        for (uint8_t i = 0; i < chunk_len; i++) {
            uint8_t ch;
            if (pending_lf) {
                ch = 0x0A; /* LF */
                pending_lf = 0;
            } else {
                char c = *src++;
                if (c == '\n') {
                    ch = 0x0D; /* CR */
                    pending_lf = 1;
                } else {
                    ch = (uint8_t)c;
                }
            }
            SUB_SHARED_RAM[offset + i] = ch;
        }

        sub_halt_release();

        remaining -= chunk_len;
        is_first = 0;
    }
}
