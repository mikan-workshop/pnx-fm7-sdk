
    .section .text.startup,"ax",@progbits
    .globl _start
_start:
    ; スタック上の引数を取り出して退避
    ; 0,s = 戻り番地, 2,s = 第1引数(V%アドレス), 4,s = 第2引数(T$ディスクリプタアドレス)
    ldx     2,s             ; X = 第1引数 (int16_t *)
    ldu     4,s             ; U = 第2引数 (fbasic_str_t *)
    pshs    u,x             ; 引数2つを退避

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
    ; 退避しておいた DP と引数を復元し、C関数の引数としてスタックに積む
    puls    a               ; A = 元の DP
    puls    x,u             ; X = 第1引数, U = 第2引数
    pshs    a               ; 元の DP を退避
    pshs    u               ; C関数 第2引数 (スタック渡し)
    ; C関数 第1引数は X レジスタでそのまま渡す
    jsr     call_main
    leas    2,s             ; C関数 第2引数のスタックをクリーンアップ

    ; DP レジスタを元の値 (F-BASIC 用) に復元して戻る
    puls    a
    tfr     a,dp
    rts
