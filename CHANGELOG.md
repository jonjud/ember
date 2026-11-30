# EMBER Engine Changelog

Historical implementation milestones moved from the internal project-status log. Entries are grouped by date; links point to the corresponding commit or CI run where one was recorded.

## 2026-11-30

- [Graph Canvas pan/zoom](https://github.com/jonjud/ember/actions/runs/46288251018) — Windows Debug and Release passed.
- Code Relationship Graph LSP framing regression test added for malformed headers while a request is pending; Windows CI validation was pending at the time of the source log.
- Optional real-clangd integration test added for initialization and caller-to-callee outgoing-call resolution; CTest skips with code 77 when clangd is absent.

## 2026-11-29

- [Theme System v1](https://github.com/jonjud/ember/actions/runs/46223608000) — shared Dark/Light palette tokens; Windows Debug and Release passed.
- [Theme persistence and exchange v1](https://github.com/jonjud/ember/actions/runs/46228187551) — preferences and validated `.embertheme` import/export; passed.
- [Persist imported custom themes](https://github.com/jonjud/ember/actions/runs/46229517980) — stable per-user theme copy and safe fallback; passed.
- [Editor workspace hardening](https://github.com/jonjud/ember/actions/runs/46235011269) — DPI font-scaling follow-up; passed.
- [Markdown Renderer v1](https://github.com/jonjud/ember/actions/runs/46242823036) — tables, safe links/images, inline code and basic syntax highlighting; passed.
- [Offline documentation distribution and local override](https://github.com/jonjud/ember/actions/runs/46251637643) — installed Editor/docs/fonts layout and validated `EMBER_DOCUMENTATION_PATH`; passed.
- [Code Relationship Graph compiler database foundation](https://github.com/jonjud/ember/commit/b8e46ded581e3cc864f5c8be84da02421734df01), with Windows path fixture correction in [eeb4e84](https://github.com/jonjud/ember/commit/eeb4e848ac71c5b442ba100889e91775a9e7b3b4) — Windows Debug and Release passed.
- [LSP process adapter and binary-mode fixture](https://github.com/jonjud/ember/actions/runs/46263455562) — passed.
- Optional clangd discovery, Project Settings path override, project-relative compilation database selection, LSP call hierarchy, and graph data model were added in successive slices.
- [LSP call hierarchy API](https://github.com/jonjud/ember/actions/runs/46280274489) — Windows Debug and Release passed.
- [Code Relationship Graph Explorer model-link fix](https://github.com/jonjud/ember/actions/runs/46285782852) — passed.

## 2026-11-28

- [Engine Logger API](https://github.com/jonjud/ember/actions/runs/46117251072), [Editor Log Window](https://github.com/jonjud/ember/actions/runs/46117795488), and [Logger sinks / Scene diagnostics](https://github.com/jonjud/ember/actions/runs/46130841060) — bounded logging, Console/File sinks and diagnostic forwarding; passed.
- [Log filters](https://github.com/jonjud/ember/actions/runs/46131695550) and [log rotation/runtime separation](https://github.com/jonjud/ember/actions/runs/46132259115) — passed.
- [Standalone runtime, exporter and Editor export workflow](https://github.com/jonjud/ember/actions/runs/46146571294) — automated Windows tests passed; manual export verification remained pending.
- [Project Templates](https://github.com/jonjud/ember/actions/runs/46149415103) — Blank 2D, 2D Starter and New Project workflow passed automated tests.
- [Lua backend and language-tagged Script Assets](https://github.com/jonjud/ember/actions/runs/46097066791) — Windows Debug and Release passed.
- [Editor Scene Undo/Redo](https://github.com/jonjud/ember/actions/runs/46156677787), [multi-selection](https://github.com/jonjud/ember/actions/runs/46157659408), [Parent/Child Scene Hierarchy](https://github.com/jonjud/ember/actions/runs/46160846388), and [Multi-edit Inspector](https://github.com/jonjud/ember/actions/runs/46166314445) — Windows Debug and Release passed.

## 2026-11-27

- [PhysicsWorld wrapper](https://github.com/jonjud/ember/actions/runs/45925546626), [Physics components](https://github.com/jonjud/ember/actions/runs/45929634947), [Scene Physics integration](https://github.com/jonjud/ember/actions/runs/45935434409), [Physics Debug Overlay](https://github.com/jonjud/ember/actions/runs/45937028116), [contact events](https://github.com/jonjud/ember/actions/runs/45939999840), [raycast/overlap queries](https://github.com/jonjud/ember/actions/runs/45941862568), and [query filters](https://github.com/jonjud/ember/actions/runs/45945132511) — automated Windows tests passed.
- [Multi-collider Inspector](https://github.com/jonjud/ember/actions/runs/45959345669) and [multi-collider Debug Overlay](https://github.com/jonjud/ember/actions/runs/45961198358) — passed.
- [Audio runtime controls and edge-case tests](https://github.com/jonjud/ember/actions/runs/46003199338) — passed.
- [UI Button click dispatch](https://github.com/jonjud/ember/actions/runs/46011291135), [UI callback integration](https://github.com/jonjud/ember/actions/runs/46013967857), and [viewport-aware UI input](https://github.com/jonjud/ember/actions/runs/46014213385) — passed.
- Windows Editor verification for UI, Audio, Physics Joints and multi-collider workflows was recorded as user-confirmed in the source status log.
