ENTRY(_start)

/* common.mk から渡される __load_addr と __mem_size を元に自動計算 */
__dp_base  = __load_addr + __mem_size - 0x0200;
__dp_page  = __dp_base >> 8;
__ram_size = __mem_size - 0x0200;

/* llvm-mc6809 仮想レジスタ定義（自動計算された __dp_base に配置） */
PROVIDE(__rs0   = __dp_base + 0x00);
PROVIDE(__rs0hi = __dp_base + 0x00);
PROVIDE(__rs0lo = __dp_base + 0x01);
PROVIDE(__rs1   = __dp_base + 0x02);
PROVIDE(__rs1hi = __dp_base + 0x02);
PROVIDE(__rs1lo = __dp_base + 0x03);
PROVIDE(__rs2   = __dp_base + 0x04);
PROVIDE(__rs2hi = __dp_base + 0x04);
PROVIDE(__rs2lo = __dp_base + 0x05);
PROVIDE(__rs3   = __dp_base + 0x06);
PROVIDE(__rs3hi = __dp_base + 0x06);
PROVIDE(__rs3lo = __dp_base + 0x07);
PROVIDE(__rs4   = __dp_base + 0x08);
PROVIDE(__rs4hi = __dp_base + 0x08);
PROVIDE(__rs4lo = __dp_base + 0x09);
PROVIDE(__rs5   = __dp_base + 0x0A);
PROVIDE(__rs5hi = __dp_base + 0x0A);
PROVIDE(__rs5lo = __dp_base + 0x0B);
PROVIDE(__rs6   = __dp_base + 0x0C);
PROVIDE(__rs6hi = __dp_base + 0x0C);
PROVIDE(__rs6lo = __dp_base + 0x0D);
PROVIDE(__rs7   = __dp_base + 0x0E);
PROVIDE(__rs7hi = __dp_base + 0x0E);
PROVIDE(__rs7lo = __dp_base + 0x0F);

SECTIONS
{
    . = __load_addr;

    .text : {
        KEEP(*(.text.startup))
        *(.text*)
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    }

    /* 確保した RAM 領域をオーバーしていないかリンク時に自動チェック */
    ASSERT((. - __load_addr) <= __ram_size, "Error: Program size exceeded allocated RAM region!")

    /DISCARD/ : {
        *(.comment)
        *(.note*)
    }
}
