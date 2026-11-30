#!/usr/bin/env python3
"""Ensure every CMake FetchContent dependency has a third-party notice entry."""
from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
CMAKE_FILE = ROOT / "CMakeLists.txt"
NOTICES_FILE = ROOT / "THIRD_PARTY_NOTICES.md"

def main() -> int:
    cmake_text = CMAKE_FILE.read_text(encoding="utf-8")
    notices_text = NOTICES_FILE.read_text(encoding="utf-8")
    dependencies = sorted(set(re.findall(
        r"FetchContent_Declare\s*\(\s*([A-Za-z0-9_]+)", cmake_text
    )))
    missing = [
        name for name in dependencies
        if not re.search(r"^##\s+" + re.escape(name) + r"\s*$", notices_text, re.MULTILINE)
    ]
    if missing:
        print("Missing third-party notice entries: " + ", ".join(missing), file=sys.stderr)
        return 1
    print(f"Validated third-party notices for {len(dependencies)} FetchContent dependencies.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
