# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Active branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Latest completed milestone: Task 9 Lua runtime API, source cache and diagnostics.
- Task 9 PR #9 was squash-merged to `develop` as `0a4d7741d6fa210e2f8384dfcfe6b87aa459fae1`.
- CI for Task 9 passed Windows Debug, Windows Release and Linux Clang ASan + UBSan (run [46384216875](https://github.com/jonjud/ember/actions/runs/46384216875)).
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.

## Now

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration.
- Design proposal: [TASK4_RENDERING_ORIGIN_DESIGN.md](TASK4_RENDERING_ORIGIN_DESIGN.md). Recommended Option A preserves top-left Transform2D semantics and adds a normalized pivot; legacy components default to top-left, new components to center.
- Implementation is blocked until the maintainer approves the design. Keep the design and implementation in separate PRs.
- Keep each implementation slice in its own PR. Do not merge without maintainer approval.

## Next

- Task 13 — Editor theme and typography.
- Task 5 — split EditorApplication into EditorContext and focused panels; mechanical refactor only.
- Task 3 — expanded Lua gameplay API and sample project; depends on Tasks 4 and 9 and requires its own API design approval.
- Continue to use the approved task order recorded in EMBER_AI_TASKS.md.

## Blocked / maintainer verification

- Task 4 implementation awaits approval of the pivot/origin design.
- Manual Windows verification remains required for creating/opening both project templates, Play Mode movement, exporting a project, and launching the export outside the Editor. Do not mark these complete until the maintainer confirms them.
- Editor visual behavior across DPI settings and physical audio-device behavior require manual verification where applicable.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor, export-on-another-machine, DPI, or physical audio-device verification. Record those separately and link the relevant checklist.
