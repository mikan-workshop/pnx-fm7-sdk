
#!/usr/bin/env bash
set -euo pipefail

SRC_DIR="/tmp/m6809-gdb-src"
BUILD_DIR="/tmp/m6809-gdb-build"

rm -rf "${SRC_DIR}" "${BUILD_DIR}"
mkdir -p "${SRC_DIR}" "${BUILD_DIR}"

echo "[1/3] Cloning m6809-gdb-llvm (branch: main)..."
git clone --depth 1 -b main https://github.com/shiranui-deco/m6809-gdb-llvm.git "${SRC_DIR}/m6809-gdb-llvm"

echo "[2/3] Configuring and building m6809-gdb..."
cd "${BUILD_DIR}"
"${SRC_DIR}/m6809-gdb-llvm/configure" \
  --target=m6809-unknown-none \
  --program-prefix=m6809- \
  --prefix=/usr/local \
  --disable-binutils \
  --disable-ld \
  --disable-gas \
  --disable-gprof \
  --disable-sim \
  --disable-werror

make -j"$(nproc)" all-gdb
make install-gdb

echo "[3/3] Cleaning up temporary build directories..."
rm -rf "${SRC_DIR}" "${BUILD_DIR}"
echo "Done! Installed: $(which m6809-gdb)"
