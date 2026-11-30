#!/usr/bin/env python3
"""Validate EMBER's offline documentation catalog and runnable-example index."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DOCS = ROOT / "docs"
CATALOG = DOCS / "knowledge-hub" / "catalog.json"
EXAMPLES = ROOT / "examples" / "catalog.json"
ALLOWED_CATEGORIES = {
    "overview", "guide", "reference", "design", "troubleshooting",
    "verification", "release-notes", "examples",
}
ALLOWED_SECTIONS = {
    "getting-started", "tutorials", "feature-guides", "api-reference",
    "troubleshooting", "release-notes", "example-projects", "verification",
}
ERRORS: list[str] = []


def fail(message: str) -> None:
    ERRORS.append(message)


def load_json(path: Path) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
        if not isinstance(value, dict):
            fail(f"{path.relative_to(ROOT)}: root must be an object")
            return {}
        return value
    except (OSError, json.JSONDecodeError) as exc:
        fail(f"{path.relative_to(ROOT)}: cannot read valid JSON ({exc})")
        return {}


def validate_version(data: dict, label: str, engine_version: str) -> None:
    if data.get("schema_version") != 1:
        fail(f"{label}: schema_version must be 1")
    if data.get("engine_version") != engine_version:
        fail(f"{label}: engine_version must match CMake project version {engine_version}")


def main() -> int:
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    match = re.search(r"project\(EMBER\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)", cmake)
    if not match:
        fail("CMakeLists.txt: cannot determine EMBER project version")
        engine_version = ""
    else:
        engine_version = match.group(1)

    catalog = load_json(CATALOG)
    validate_version(catalog, "documentation catalog", engine_version)
    if catalog.get("default_locale") != "en":
        fail("documentation catalog: default_locale must be a supported locale (currently en)")
    pages = catalog.get("pages")
    if not isinstance(pages, list) or not pages:
        fail("documentation catalog: pages must be a non-empty array")
        pages = []

    seen_ids: set[str] = set()
    seen_paths: set[str] = set()
    for index, page in enumerate(pages):
        label = f"documentation catalog pages[{index}]"
        if not isinstance(page, dict):
            fail(f"{label}: entry must be an object")
            continue
        required = ("id", "title", "path", "category", "section", "summary", "locale", "engine_version", "tags")
        for key in required:
            if key not in page:
                fail(f"{label}: missing {key}")
        page_id = page.get("id")
        if not isinstance(page_id, str) or not page_id.strip():
            fail(f"{label}: id must be a non-empty string")
        elif page_id in seen_ids:
            fail(f"{label}: duplicate id {page_id}")
        else:
            seen_ids.add(page_id)
        relative = page.get("path")
        if not isinstance(relative, str) or not relative or Path(relative).is_absolute():
            fail(f"{label}: path must be a relative docs path")
            continue
        if relative in seen_paths:
            fail(f"{label}: duplicate path {relative}")
        seen_paths.add(relative)
        resolved = (DOCS / relative).resolve()
        if DOCS.resolve() not in resolved.parents or not resolved.is_file() or resolved.suffix.lower() != ".md":
            fail(f"{label}: path must resolve to an existing Markdown file under docs/: {relative}")
        if page.get("category") not in ALLOWED_CATEGORIES:
            fail(f"{label}: unsupported category {page.get('category')}")
        if page.get("section") not in ALLOWED_SECTIONS:
            fail(f"{label}: unsupported navigation section {page.get('section')}")
        if page.get("locale") != "en":
            fail(f"{label}: locale must be en until translated content is added")
        if page.get("engine_version") != engine_version:
            fail(f"{label}: page engine_version must match {engine_version}")
        if not isinstance(page.get("tags"), list) or not page.get("tags") or not all(isinstance(tag, str) and tag.strip() for tag in page.get("tags", [])):
            fail(f"{label}: tags must be a non-empty array of strings")
        if not isinstance(page.get("title"), str) or not page.get("title", "").strip():
            fail(f"{label}: title must be a non-empty string")
        if not isinstance(page.get("summary"), str) or not page.get("summary", "").strip():
            fail(f"{label}: summary must be a non-empty string")

    examples = load_json(EXAMPLES)
    validate_version(examples, "example catalog", engine_version)
    entries = examples.get("examples")
    if not isinstance(entries, list):
        fail("example catalog: examples must be an array")
        entries = []
    example_ids: set[str] = set()
    for index, entry in enumerate(entries):
        label = f"example catalog examples[{index}]"
        if not isinstance(entry, dict):
            fail(f"{label}: entry must be an object")
            continue
        for key in ("id", "title", "description", "project_path", "engine_version", "status", "tags"):
            if key not in entry:
                fail(f"{label}: missing {key}")
        example_id = entry.get("id")
        if not isinstance(example_id, str) or not example_id.strip() or example_id in example_ids:
            fail(f"{label}: id must be a unique non-empty string")
        else:
            example_ids.add(example_id)
        if entry.get("status") not in {"planned", "experimental", "runnable"}:
            fail(f"{label}: status must be planned, experimental or runnable")
        if entry.get("engine_version") != engine_version:
            fail(f"{label}: engine_version must match {engine_version}")
        project_path = entry.get("project_path")
        if entry.get("status") == "runnable":
            if not isinstance(project_path, str) or not project_path:
                fail(f"{label}: runnable entry requires project_path")
            elif not (ROOT / project_path / ".emberproject").is_file():
                fail(f"{label}: runnable project must contain a .emberproject file at {project_path}")
        if not isinstance(entry.get("tags"), list):
            fail(f"{label}: tags must be an array")

    if ERRORS:
        print("EMBER documentation validation failed:")
        for error in ERRORS:
            print(f" - {error}")
        return 1
    print(f"EMBER documentation validation passed: {len(pages)} pages, {len(entries)} example entries, Engine {engine_version}.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
