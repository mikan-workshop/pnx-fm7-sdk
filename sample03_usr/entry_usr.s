
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    ; F-BASIC からの引数 (A = 型コード, X = アドレス) を最優先で退避
    pshs    x,a

    ; DP レジスタを退避し、仮想レジスタ用ページ (__dp_page) を設定
    tfr     dp,a
    pshs    a
    lda     #__dp_page
    tfr     a,dp

    ; .bss セクションのゼロクリア
    ldx     #__bss_start
    cmpx    #__bss_end
    beq     .Lcall_main
.Lclear_bss:
    clr     ,x+
    cmpx    #__bss_end
    blo     .Lclear_bss

.Lcall_main:
    ; 退避した値を復元
    puls    a               ; A = 元の DP
    puls    b,x             ; B = 型コード (元の A), X = アドレス (元の X)
    pshs    x,b,a           ; 元の DP, 型コード, アドレス を再退避 (終了時に復元するため)

    ; llvm-mc6809 ABI に合わせて引数をセット
    ; 第1引数 (uint8_t type) -> B レジスタ (すでに B に入っている)
    ; 第2引数 (uint16_t addr) -> X レジスタ (すでに X に入っている)
    jsr     usr_main

    ; 元の DP と、F-BASIC が戻り値判定に使う A(型コード)・X(アドレス) を復元して戻る
    puls    a,b,x           ; A = 元の DP, B = 型コード, X = アドレス
    tfr     a,dp
    tfr     b,a             ; A = 型コード に戻す
    rts
