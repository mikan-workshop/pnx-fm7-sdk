
#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE}")" && pwd)"
cd "${SCRIPT_DIR}"

echo "[1/3] Installing npm dependencies..."
npm install

echo "[2/3] Compiling TypeScript..."
npm run compile

echo "[3/3] Packaging .vsix..."
npm install --no-save @vscode/vsce@2.15.0
node -e 'global.File = class File {}; process.argv = ["node", "vsce", "package"]; require("./node_modules/@vscode/vsce/vsce");'

echo "Done! Generated: $(ls -1 "${SCRIPT_DIR}"/*.vsix)"
