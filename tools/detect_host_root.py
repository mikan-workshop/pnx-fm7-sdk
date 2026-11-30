
#!/usr/bin/env python3
import os
import re
from pathlib import Path

def detect_host_root() -> str:
    env_root = os.environ.get("WIN_ROOT", "").strip()
    if env_root:
        return env_root.replace("\\", "/").rstrip("/")

    # このスクリプト (tools/detect_host_root.py) の親の親をワークスペースルートとする
    workspace_root = str(Path(__file__).resolve().parent.parent)

    try:
        with open("/proc/self/mountinfo", "r", encoding="utf-8") as f:
            for line in f:
                parts = line.split(" - ")
                if len(parts) != 2:
                    continue
                left = parts[0].split()
                if len(left) < 5:
                    continue
                root_path = left[3]
                mount_point = left[4]
                if mount_point == workspace_root:
                    # Docker Desktop Windows 例: /run/desktop/mnt/host/c/work/pnx-fm7-sdk
                    m = re.match(r"^/run/desktop/mnt/host/([a-zA-Z])/(.*)$", root_path)
                    if m:
                        drive = m.group(1).upper()
                        rest = m.group(2)
                        return f"{drive}:/{rest}".rstrip("/")
                    # WSL / Linux / macOS 直接パス例: /mnt/c/work/pnx-fm7-sdk
                    m2 = re.match(r"^/mnt/([a-zA-Z])/(.*)$", root_path)
                    if m2:
                        drive = m2.group(1).upper()
                        rest = m2.group(2)
                        return f"{drive}:/{rest}".rstrip("/")
                    return root_path.rstrip("/")
    except Exception:
        pass

    return "."

if __name__ == "__main__":
    print(detect_host_root())
