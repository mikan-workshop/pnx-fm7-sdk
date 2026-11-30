# Phoenix FM-7 Software Development Kit (pnx-fm7-sdk)

富士通 **FM-7**（MC6809）向けのモダン C 言語開発環境です。  
**Clang/LLVM 24 (`llvm-mc6809`)** によるコンパイル、**DWARF 対応 `m6809-gdb` (GDB 17.2.90)** によるソースレベルデバッグ、**eFM7** エミュレータとの自動連携、専用 **VS Code 拡張機能** を統合しています。

---

## 主な特徴

- **最新 Clang/LLVM 24 (`llvm-mc6809`) ターゲット対応**
  - モダンな C 言語（C11/C17）および組み込み向け C++ サブセット（例外・RTTI・STL を除くクラスやテンプレート等）で、FM-7 用バイナリ（`.bin` / `.d77`）を直接ビルド可能。
- **ネイティブ MC6809 ソースレベルデバッグ (`m6809-gdb` + `eFM7`)**
  - `.debug_frame` (DWARF CFI) に対応した `m6809-gdb` により、ブレークポイント、ステップ実行（`F10` / `F11`）、ローカル変数・ウォッチ式監視、コールスタック表示、MC6809 レジスタ（`CC, A, B, DP, X, Y, U, S, PC`）の確認がネイティブに動作します。
- **F-BASIC 全 3 呼び出し方式のサンプル収録**
  - `sample01_exec`: `LOADM` & `EXEC` によるスタンドアロン実行（**F-BASIC V3.0 / V3.3 / V3.4 対応**）
  - `sample02_call`: F-BASIC `CALL` 文からの引数・文字列受け渡し（**F-BASIC V3.3 / V3.4 対応**）
  - `sample03_usr`: F-BASIC `DEF USR` / `USR()` 関数からの数値演算・戻り値連携（**F-BASIC V3.0 / V3.3 / V3.4 対応**）
- **実行形態 (`EXEC_MODE`) と C ライブラリモデル (`LIB_MODEL`) の 2 軸設計**
  - **実行形態 (`EXEC_MODE`)**
    - `fbasic`（**実装済・デフォルト**）: F-BASIC 共存・プラグイン実行向け
    - `baremetal`（*今後対応予定*）: OS なしのブートストラップ起動・ハードウェア直叩き向け
  - **ライブラリモデル (`LIB_MODEL`)**
    - `minimal`（**実装済・デフォルト**）: 標準 libc を使わない最小ランタイム構成（独自軽量 `printf` / `snprintf` 搭載）
    - `picolibc`（*今後対応予定*）: 組み込み・レトロCPU向け軽量標準 C ライブラリ（`stdio.h` / `string.h` / `stdlib.h`）
- **FM-7 サブシステム画面出力ラッパー (`fm7_puts`)**
  - サブCPU BIOS (`OUTCHR` / `CONTINUE $64`) 経由での直接コンソール画面出力（整数・文字フォーマット対応）を標準搭載。
- **専用 VS Code 拡張機能 (`pnx-fm7-tools`)**
  - MC6809 レジスタ＆コンディションコード（`E F H I N Z V C`）のリアルタイム表示
  - FM-7 メモリダンプビュー（16進数＋ASCII 表示・任意アドレス指定）

---

## クイックスタート

### 1. リポジトリのクローンと Dev Container の起動
1. 本リポジトリを任意のフォルダにクローンします。
2. VS Code でフォルダを開き、**「コンテナーで再度開く（Reopen in Container）」** を選択します。
3. 初回のみ、`.vscode/settings.json.example` をコピーして `.vscode/settings.json` を作成し、ホスト OS 側のクローン先パスを設定します。
   ```json
   {
       "fm7.hostWorkspaceRoot": "C:/pnx-fm7-sdk"
   }
   ```

### 2. ビルド方法
コンテナ内のターミナルから各サンプルディレクトリで `make` を実行します。

```bash
cd sample02_call
make                                       # デフォルト (fbasic / minimal) で testprog.d77 を生成
make EXEC_MODE=baremetal LIB_MODEL=picolibc # 将来の拡張モデル指定例
```

### 3. VS Code 拡張機能について
Dev Container の初回起動時に `vscode-extension/pnx-fm7-tools-0.1.0.vsix` が自動生成・自動インストールされます。

### 4. デバッグ実行（`F5`）
1. システムディスク（DISK F-BASIC）でブートした状態の **eFM7** を用意し、GDB スタブを有効にして待機させます（詳細は「[eFM7 エミュレータとの連携について](#efm7-エミュレータとの連携について)」を参照）。
2. サンプルの `main.c`（例: `sample02_call/main.c`）を開き、任意の行にブレークポイントを置きます。
3. **`F5`** を押すと、ビルド・D77 自動マウント・`RUN"TEST.BAS"` 実行・ブレーク停止までが自動で行われます。

---

## ディレクトリ構成

- `.devcontainer/`: Docker / Dev Container 構築定義
- `common/`: リンカスクリプト (`fm7.ld`)・起動ルーチン・サブシステム出力 (`fm7_sub.c`)・軽量 `printf` (`stdio_min.c`)・共通ビルド定義 (`common.mk`)
- `sample01_exec/`: `EXEC` 呼び出しサンプル
- `sample02_call/`: `CALL` 呼び出しサンプル
- `sample03_usr/`: `USR()` 関数サンプル
- `tools/`: D77 ディスクイメージ生成ツール (`make_d77.py`)・`m6809-gdb` ビルドスクリプト (`build_m6809_gdb.sh`)
- `vscode-extension/`: FM-7 / MC6809 開発支援 VS Code 拡張機能
- `docs/`: デバッグおよび環境構築ドキュメント

## m6809-gdb（DWARF フレーム解析対応版）について

本環境では、Ciaran Anscomb 氏の `m6809-gdb` をベースに `llvm-mc6809` の `.debug_frame` (DWARF CFI) レジスタ番号マッピングとプロローグ巻き戻し対応を追加したカスタム版を使用しています。

- **ソースリポジトリ**: [shiranui-deco/m6809-gdb-llvm](https://github.com/shiranui-deco/m6809-gdb-llvm) (`main` ブランチ)
- **自動ビルドスクリプト**: `tools/build_m6809_gdb.sh`

Dev Container 構築時に自動でビルド・インストールされますが、手動で再ビルドする場合はコンテナ内で以下を実行してください。

```bash
./tools/build_m6809_gdb.sh
```

## VS Code 拡張機能（`pnx-fm7-tools`）のビルドと導入

Dev Container の初回起動時に `vscode-extension/pnx-fm7-tools-0.1.0.vsix` が自動生成・自動インストールされます（手動で再ビルドする場合は以下を実行してください）。

```bash
./vscode-extension/build_vsix.sh
```

生成された `.vsix` ファイルを VS Code のエクスプローラーで右クリックし、**「Install Extension VSIX」** を選択してウィンドウを再読み込みすると有効になります。

## eFM7 エミュレータとの連携について

本環境のリモートデバッグ機能は、MC6809 ネイティブ GDB スタブ（`GDB_ARCH_M6809_NATIVE`）および `monitor autorun` に対応した **eFM7**（Common Source Code Project 拡張版 `csp-ex`）と連携して動作します。

- **対応エミュレータ**: [shiranui-deco/csp-ex](https://github.com/shiranui-deco/csp-ex)（`eFM7` ターゲット / GDB リモートサーバー対応版）
- **通信方式**: TCP/IP ソケット経由の GDB リモートシリアルプロトコル（コンテナ内から `host.docker.internal:1234` へ接続）
- **F5 実行時の自動連携フロー**:
  1. VS Code で `F5` を押すと、ターゲットのビルドと同時にワークスペースルートへ `.gdb_autorun`（生成された `.d77` の相対パスと `RUN"TEST.BAS"` コマンド）が出力されます。
  2. `m6809-gdb` が eFM7 に接続し、`monitor autorun` コマンドを送信します。
  3. eFM7 が `.gdb_autorun` を読み込み、対象ドライブへの D77 自動マウント・`RUN"TEST.BAS"` の自動入力を実行し、C 言語のブレークポイントで停止します。

### eFM7 側の準備手順（重要）
ビルドで生成される `.d77` はユーザープログラム専用ディスク（システムなし）のため、**事前にシステムディスクで F-BASIC をブートしておく必要があります**。

1. `csp-ex` からビルドした **eFM7** を起動します（GDB リモートサーバーはデフォルトでポート `1234` にて自動待機状態になります）。
2. ドライブ 0 にシステムディスク（**DISK F-BASIC V3.0 / V3.3 / V3.4**、`sample02_call` を試す場合は **V3.3 または V3.4**）をセットしてブートし、F-BASIC が起動した状態にします。
3. VS Code 側で `F5` を押すと、自動で接続・D77 マウント・実行・ブレーク停止が開始されます。

## 謝辞（Acknowledgments）

本 SDK の構築および動作確認にあたっては、以下の素晴らしいオープンソースプロジェクトの成果に深く感謝いたします。

- **llvm-mc6809**（MC6809 / HD6309 ターゲット対応 Clang/LLVM バックエンド）
  - 作者: **Mark R V Murray (`markrvmurray`)** 氏（およびベースとなった `llvm-mos` プロジェクトの皆様）
  - リポジトリ: [markrvmurray/llvm-mc6809](https://github.com/markrvmurray/llvm-mc6809)
- **m6809-gdb**（MC6809 ターゲット対応 GNU Debugger）
  - 作者: **Ciaran Anscomb** 氏（および DWARF CFI 対応拡張版 [shiranui-deco/m6809-gdb-llvm](https://github.com/shiranui-deco/m6809-gdb-llvm)）
  - 公式サイト: [6809 GDB](https://www.6809.org.uk/dragon/m6809-gdb.shtml)
- **Common Source Code Project (CSP)**（FM-7 エミュレータ `eFM7` の基盤）
  - 作者: **武田 俊也（TAKEDA, toshiya）** 氏（および拡張版 [shiranui-deco/csp-ex](https://github.com/shiranui-deco/csp-ex)）
  - 公式サイト: [Common Source Code Project](https://takeda-toshiya.my.coocan.jp/common/index.html)

## ライセンス

- 本リポジトリ内のオリジナルコード（サンプルコード、リンカスクリプト、ビルドスクリプト、Python ツール、VS Code 拡張機能）は **MIT License** のもとで公開されています。
- 本環境が参照・ビルドする `m6809-gdb-llvm` には **GNU General Public License v3 (GPLv3)** が適用されます。
