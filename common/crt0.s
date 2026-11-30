
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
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
    jsr     main

    ; DP レジスタを元の値 (F-BASIC 用) に復元して戻る
    puls    a
    tfr     a,dp
    rts
