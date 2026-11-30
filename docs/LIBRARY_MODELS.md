# 実行形態・ライブラリモデル仕様書（LIBRARY_MODELS.md）

本プロジェクト（`pnx-fm7-sdk`）では、ターゲットとする実行環境と利用可能なメモリ容量に応じて、ビルド時に **実行形態（`EXEC_MODE`）** と **C ライブラリモデル（`LIB_MODEL`）** の 2 軸を切り替えられる設計を採用しています。

---

## 1. 実行形態（`EXEC_MODE`）概要

| モデル名 (`EXEC_MODE`) | プリプロセッサマクロ | 対象環境・メモリ空間 | 実装状況 |
| :--- | :--- | :--- | :--- |
| **`fbasic`**<br>*(デフォルト)* | `FM7_EXEC_FBASIC` | **F-BASIC サブルーチン連携**（`EXEC` / `CALL` / `USR`）<br>RAM: `&H6000〜&H7DFF`（F-BASIC 領域を温存） | **実装済** |
| **`baremetal`** | `FM7_EXEC_BAREMETAL` | **ブートストラップ起動 / スタンドアロン**（OS なし直叩き）<br>RAM: フル RAM 空間（`0x0400〜`）を占有 | *今後実装予定* |

---

## 2. ライブラリモデル（`LIB_MODEL`）概要

| モデル名 (`LIB_MODEL`) | プリプロセッサマクロ | 特徴・提供機能 | 実装状況 |
| :--- | :--- | :--- | :--- |
| **`minimal`**<br>*(デフォルト)* | `FM7_LIB_MINIMAL` | **最小ランタイム（標準 libc なし）**<br>`memcpy`, `memset`, 16bit 乗除算・シフト, printf / snprintf（サブCPU画面出力）のみリンク | **実装済** |
| **`picolibc`** | `FM7_LIB_PICOLIBC` | **軽量標準 C ライブラリ**<br>`printf`（サブCPU画面出力）、`malloc`、`<string.h>` 等 | *今後実装予定* |

---

## 3. 共通ビルドシステム構成（`common/common.mk`）

すべてのサンプル・プロジェクトで同一のビルド手順とモデル切り替えを実現するため、共通定義ファイル `common/common.mk` を使用します。

```makefile
# common/common.mk
# 使用法: make [EXEC_MODE=fbasic|baremetal] [LIB_MODEL=minimal|picolibc]

CC      = mc6809-clang
LD      = mc6809-ld
OBJCOPY = mc6809-objcopy
PYTHON  = python3

COMMON_DIR ?= ../common
TOOLS_DIR  ?= ../tools

SAMPLE_DIR := $(notdir $(CURDIR))

# デフォルトの実行形態・ライブラリモデル
EXEC_MODE  ?= fbasic
LIB_MODEL  ?= minimal

ASFLAGS = -g -gdwarf-4
CFLAGS  = -O0 -g -gdwarf-4 -I$(COMMON_DIR)

# 1. 実行形態 (EXEC_MODE) ごとの設定分岐
ifeq ($(EXEC_MODE),fbasic)
    CFLAGS    += -DFM7_EXEC_FBASIC
    LDSCRIPT   = $(COMMON_DIR)/fm7.ld
    LOAD_ADDR ?= 0x6000
    MEM_SIZE  ?= 0x2000
else ifeq ($(EXEC_MODE),baremetal)
    CFLAGS    += -DFM7_EXEC_BAREMETAL
    LDSCRIPT   = $(COMMON_DIR)/fm7_baremetal.ld
    LOAD_ADDR  = 0x0400
    MEM_SIZE  ?= 0x7C00
else
    $(error Unknown EXEC_MODE '$(EXEC_MODE)'. Choose fbasic or baremetal.)
endif

# 2. ライブラリモデル (LIB_MODEL) ごとの設定分岐
ifeq ($(LIB_MODEL),minimal)
    CFLAGS      += -DFM7_LIB_MINIMAL
    COMMON_SRCS  = $(COMMON_DIR)/string_min.c $(COMMON_DIR)/rt_math.c $(COMMON_DIR)/fm7_sub.c $(COMMON_DIR)/stdio_min.c
    EXTRA_LIBS   =
else ifeq ($(LIB_MODEL),picolibc)
    CFLAGS      += -DFM7_LIB_PICOLIBC -isystem /opt/fm7-libc/picolibc/include
    COMMON_SRCS  = $(COMMON_DIR)/rt_math.c $(COMMON_DIR)/syscalls_fm7.c
    EXTRA_LIBS   = -L/opt/fm7-libc/picolibc/lib -lc
else
    $(error Unknown LIB_MODEL '$(LIB_MODEL)'. Choose minimal or picolibc.)
endif

LDFLAGS = -T $(LDSCRIPT) --defsym=__load_addr=$(LOAD_ADDR) --defsym=__mem_size=$(MEM_SIZE)
TARGET  = testprog

# 共通ソースのオブジェクト名（サンプルフォルダ内に生成）
COMMON_OBJS = $(notdir $(COMMON_SRCS:.c=.o))

all: $(TARGET).d77
	@printf "%s/%s.d77\nRUN\"TEST.BAS\"\n" "$(SAMPLE_DIR)" "$(TARGET)" > ../.gdb_autorun
	@echo "[$(EXEC_MODE)/$(LIB_MODEL)] Updated ../.gdb_autorun -> $(SAMPLE_DIR)/$(TARGET).d77"

# 共通Cソースのコンパイルルール
%.o: $(COMMON_DIR)/%.c $(COMMON_DIR)/fm7.h
	$(CC) $(CFLAGS) -c $< -o $@

# サンプル固有の.c / .s コンパイルルール
%.o: %.c $(COMMON_DIR)/fm7.h
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.s
	$(CC) $(ASFLAGS) -c $< -o $@

%.o: $(COMMON_DIR)/%.s
	$(CC) $(ASFLAGS) -c $< -o $@

$(TARGET).elf: $(STARTUP_OBJ) $(COMMON_OBJS) $(APP_OBJS) $(LDSCRIPT)
	$(LD) $(LDFLAGS) $(STARTUP_OBJ) $(COMMON_OBJS) $(APP_OBJS) $(EXTRA_LIBS) -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).d77: $(TARGET).bin TEST.BAS
	$(PYTHON) $(TOOLS_DIR)/make_d77.py $(TARGET).bin $@ TESTPROG TEST.BAS $(LOAD_ADDR)

clean:
	rm -f *.o *.elf *.bin *.d77
```

---

## 4. C ソースコード側でのモデル判定（`common/fm7.h`）

`common/fm7.h` 内でコンパイラマクロを判定し、モデルに応じた標準ヘッダやプロトタイプ宣言を自動的に切り替えます。

```c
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
```
