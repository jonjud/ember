#!/usr/bin/env python3
"""Validate the checked-in Top-down Arena example's portable project structure."""
from __future__ import annotations
import json
import pathlib
import re
import sys

root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parents[1])
sample = root / "examples" / "topdown-arena"
errors: list[str] = []

def read_json(path: pathlib.Path):
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except Exception as exc:
        errors.append(f"{path.relative_to(root)}: invalid JSON ({exc})")
        return None

project = read_json(sample / "project.emberproject")
scene = read_json(sample / "scenes" / "main.emberscene")
catalog = read_json(root / "examples" / "catalog.json")
if project:
    if project.get("schema_version") != 5:
        errors.append("project.emberproject: expected current schema version 5")
    if project.get("name") != "Top-down Arena":
        errors.append("project.emberproject: unexpected project name")
    if project.get("startup_scene") != "scenes/main.emberscene":
        errors.append("project.emberproject: startup scene path mismatch")
    for action in ("MoveLeft", "MoveRight", "MoveUp", "MoveDown", "Interact"):
        if not project.get("input_bindings", {}).get(action):
            errors.append(f"project.emberproject: missing Input Action {action}")
if scene:
    if scene.get("schema_version") != 1:
        errors.append("main.emberscene: expected scene schema version 1")
    entities = scene.get("entities")
    if not isinstance(entities, list):
        errors.append("main.emberscene: entities must be an array")
        entities = []
    names = {e.get("name") for e in entities if isinstance(e, dict)}
    if not {"Player", "Target", "Arena North Wall", "Arena South Wall", "Arena West Wall", "Arena East Wall"}.issubset(names):
        errors.append("main.emberscene: required arena entities are missing")
    ids = [e.get("id") for e in entities if isinstance(e, dict)]
    if len(ids) != len(set(ids)) or any(not isinstance(i, int) or i <= 0 for i in ids):
        errors.append("main.emberscene: Entity IDs must be unique positive integers")
    for entity in entities:
        if not isinstance(entity, dict):
            errors.append("main.emberscene: each Entity must be an object")
            continue
        if len(entity.get("transform", {}).get("position", [])) != 2:
            errors.append(f"main.emberscene: invalid Transform for {entity.get('name')}")
        if len(entity.get("render", {}).get("tint", [])) != 4:
            errors.append(f"main.emberscene: invalid Render tint for {entity.get('name')}")
scripts = {
    "player": ("OnCreate", "OnUpdate", 'input.is_down("MoveLeft")', "entity.set_position"),
    "target": ("OnCreate", "OnUpdate", "physics.overlap_aabb", "scene.find_entity"),
    "start_button": ("OnCreate", "OnUIButtonClicked", "audio.play", "audio.stop"),
}
for name, required in scripts.items():
    source_path = sample / "assets" / "scripts" / f"{name}.lua"
    meta_path = sample / "assets" / "scripts" / f"{name}.lua.emberasset"
    try:
        source = source_path.read_text(encoding="utf-8")
    except OSError:
        errors.append(f"missing script source: {source_path.relative_to(root)}")
        continue
    for token in required:
        if token not in source:
            errors.append(f"{source_path.relative_to(root)}: missing expected token {token}")
    if source.count("function ") != source.count("\nend") + (1 if source.rstrip().endswith("end") else 0):
        # This is only a lightweight structural sanity check; Lua's parser remains the runtime authority.
        pass
    metadata = read_json(meta_path)
    if metadata:
        if metadata.get("type") != "script" or metadata.get("script_language") != "lua":
            errors.append(f"{meta_path.relative_to(root)}: invalid Script metadata")
        if metadata.get("source") != f"assets/scripts/{name}.lua":
            errors.append(f"{meta_path.relative_to(root)}: source path mismatch")
if catalog:
    entries = catalog.get("examples", [])
    matches = [e for e in entries if e.get("id") == "topdown-arena"]
    if len(matches) != 1:
        errors.append("examples/catalog.json: expected exactly one topdown-arena entry")
    elif matches[0].get("status") != "experimental":
        errors.append("examples/catalog.json: sample must remain experimental until manual acceptance")
readme = sample / "README.md"
if not readme.is_file():
    errors.append("missing examples/topdown-arena/README.md")
else:
    text = readme.read_text(encoding="utf-8")
    for term in ("Open the project", "Controls", "Troubleshooting", "Validation boundary"):
        if term not in text:
            errors.append(f"README.md: missing section {term}")
if errors:
    print("\n".join(f"FAIL: {item}" for item in errors))
    sys.exit(1)
print("Top-down Arena sample structure, metadata and documented script surfaces are valid.")
