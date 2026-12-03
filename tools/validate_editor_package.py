#!/usr/bin/env python3
"""Validate the staged, self-contained Windows EMBER Editor distribution."""

from __future__ import annotations

import json
import sys
from pathlib import Path


def fail(message: str) -> None:
    print(f"Editor package validation failed: {message}", file=sys.stderr)
    raise SystemExit(1)


def main() -> int:
    if len(sys.argv) != 2:
        fail("usage: validate_editor_package.py <package-directory>")

    root = Path(sys.argv[1]).resolve()
    if not root.is_dir():
        fail(f"package directory does not exist: {root}")

    required = (
        "ember.exe",
        "SDL3.dll",
        "SDL3_image.dll",
        "LICENSE",
        "THIRD_PARTY_NOTICES.md",
        "BUILD_INFO.txt",
        "fonts/NotoSansThai-VF.ttf",
        "fonts/OFL-NotoSansThai.txt",
        "documentation/knowledge-hub/catalog.json",
        "examples/Top-down Arena/README.md",
        "examples/Top-down Arena/project.emberproject",
        "examples/Top-down Arena/scenes/main.emberscene",
        "examples/Top-down Arena/assets/scripts/player.lua",
        "examples/Top-down Arena/assets/scripts/player.lua.emberasset",
        "examples/Top-down Arena/assets/scripts/target.lua",
        "examples/Top-down Arena/assets/scripts/target.lua.emberasset",
        "examples/Top-down Arena/assets/scripts/start_button.lua",
        "examples/Top-down Arena/assets/scripts/start_button.lua.emberasset",
    )
    missing = [item for item in required if not (root / item).is_file()]
    if missing:
        fail("missing required files: " + ", ".join(missing))

    catalog_path = root / "documentation/knowledge-hub/catalog.json"
    try:
        catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as error:
        fail(f"cannot read documentation catalog: {error}")

    pages = catalog.get("pages")
    if not isinstance(pages, list) or not pages:
        fail("documentation catalog has no pages")

    for page in pages:
        relative = page.get("path") if isinstance(page, dict) else None
        if not isinstance(relative, str) or not relative.endswith(".md"):
            fail(f"invalid documentation catalog entry: {page!r}")
        relative_path = Path(relative)
        if relative_path.is_absolute() or ".." in relative_path.parts:
            fail(f"unsafe documentation path in catalog: {relative}")
        if not (root / "documentation" / relative_path).is_file():
            fail(f"catalog page is missing from package: {relative}")

    print(
        "Editor package validation passed: "
        f"{len(required)} required files and {len(pages)} documentation pages."
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
