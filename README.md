# EMBER Engine

EMBER is a 2D-first game engine built primarily with **C++20**. The repository contains the Engine, a standalone game runtime, and an SDL3/Dear ImGui Editor. Lua 5.5.1 is an optional embedded gameplay scripting backend; it does not replace C++ as the primary implementation language.

The project is under active development. The capabilities below describe implemented systems, not a claim of production readiness.

## Current capabilities

- **2D rendering:** SDL3-based Renderer2D, sprites and primitives, camera transforms, and BMP/PNG/JPEG texture loading.
- **Scenes and components:** Entity/Component lifecycle, cloning, stable IDs, versioned JSON serialization, schema migration, and parent/child transforms.
- **Assets and projects:** asset registry and metadata, texture import settings, project configuration, and Blank 2D / 2D Starter templates.
- **Physics:** Box2D 3.2.0 behind an EMBER-owned API; rigid bodies, box/circle collider sets, joints, contact events, raycasts, and AABB overlap queries.
- **Audio:** miniaudio behind an EMBER-owned AudioEngine API, with serializable AudioSource2D components and Editor preview/playback controls.
- **Gameplay scripting:** optional embedded Lua 5.5.1 backend with per-entity script lifecycle, Entity/Transform and named Input Action access, diagnostics, and sandbox restrictions.
- **Runtime UI:** serializable 2D Canvas, Panel, Text and Button components, layout, pointer routing, and button callbacks.
- **Input:** named Input Actions, multiple key bindings, per-frame Down/Pressed/Released states, and project persistence.
- **Editor:** Scene Hierarchy, Inspector, Asset Browser, 2D viewport, gizmos, Play/Stop on an isolated Scene, Console, themes, Undo/Redo, and the offline Documentation Center.
- **Standalone runtime and export:** `ember_runtime` loads a project without the Editor; the Editor can package a Windows game export with assets and runtime dependencies.
- **Documentation and examples:** versioned offline documentation catalog and project templates under `examples/`.

See `docs/ARCHITECTURE.md` for module responsibilities and ownership boundaries, and `docs/ROADMAP.md` for planned work.

## Technology

- C++20 and CMake 3.24+
- SDL3 and SDL3_image
- Dear ImGui (Editor only)
- Box2D 3.2.0 (private physics backend)
- miniaudio (private audio backend)
- Lua 5.5.1 (optional embedded scripting backend)
- nlohmann/json

## Build and test

**CI-verified platform:** Windows with MSVC, in Debug and Release configurations. Linux and macOS are not currently claimed as supported CI platforms.

Requirements:
- Windows
- CMake 3.24 or newer
- Visual Studio 2022 with the C++ desktop workload (MSVC)
- Git, for CMake FetchContent dependencies

From a Developer PowerShell or terminal with the MSVC toolchain available:

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

For Release, replace `Debug` with `Release`. CMake FetchContent downloads the pinned third-party source dependencies during configuration.

The Editor executable is `ember.exe`; the standalone game executable is `ember_runtime.exe`. Multi-configuration generators place them under the selected configuration directory.

## Repository layout

```text
EMBER/
├── .github/workflows/       # Windows CI
├── assets/                  # Bundled Editor assets and fonts
├── docs/                    # User-facing documentation and catalog
├── examples/                # Example/template projects and index
├── src/
│   ├── Editor/              # SDL3 + Dear ImGui Editor
│   ├── Engine/
│   │   ├── Audio/
│   │   ├── Core/
│   │   ├── Math/
│   │   ├── Physics/
│   │   ├── Platform/
│   │   ├── Project/
│   │   ├── Renderer/
│   │   ├── Resources/
│   │   ├── Scene/
│   │   └── Scripting/
│   └── Runtime/             # Standalone game runtime
├── tests/                   # Automated unit/integration tests
├── tools/                   # Documentation and repository tools
├── CMakeLists.txt
├── LICENSE
└── THIRD_PARTY_NOTICES.md
```

## Design principles

1. Keep Engine/runtime code modular and Editor-only code outside `ember_engine`.
2. Keep third-party backend types behind EMBER-owned interfaces.
3. Treat 2D as the first-class target; consider 3D only after the 2D foundation is stable.
4. Prefer small, testable vertical slices over broad, unverified feature claims.

## License

EMBER uses the MIT License. Third-party dependencies retain their own licenses; see `THIRD_PARTY_NOTICES.md` for required attribution and license texts.
