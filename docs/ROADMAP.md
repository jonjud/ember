# EMBER Engine Roadmap

> Current execution order and task acceptance criteria are tracked in the maintainer-approved task brief. Live branch/CI handoff: [PROJECT_STATUS.md](PROJECT_STATUS.md).

EMBER is a 2D-first C++20 game engine. Work is prioritized around a reliable core product before expanding optional tooling and studio-oriented features.

## Now

- **Round A — release readiness:** Task 11 (license and third-party notices; maintainer must choose the EMBER license), Task 12 (documentation cleanup), and Task 10 (verify and improve build/CI). Work one task per PR.
- Preserve Windows Debug + Release as the required CI baseline. Add Linux CI only as part of the dedicated build/CI task.
- Keep the Windows export and Blank 2D / 2D Starter manual verification explicitly pending until the maintainer completes the checklist.

## Next

- **Round B — runtime stability:** Task 7 (isolate C++ Component callback exceptions), Task 8 (SceneSerializer hardening), then Task 6 (Scene runtime diagnostics, lookups, allocations and interpolation).
- **Round C — debuggability and rendering:** Task 9 starts with the shared `log` API design proposal; Task 4 starts with a rendering/pivot migration design proposal. Do not code either design-first task before approval.
- Verify Windows export and Project Templates using Task 2's automated smoke test and manual checklist; the maintainer performs and signs off the manual pass.
- **Round D — Editor quality:** Task 13 (theme and typography) and Task 5 (mechanical EditorApplication split), with no unrelated behavior changes in the refactor.
- **Round E — playable sample:** Task 3 Lua gameplay API and sample project, only after Tasks 4 and 9 and after its API design proposal is approved.

## Later

- Phase 1 — Engine Foundation: completed (application loop, input, logging and Windows CI baseline).
- Phase 2 — 2D Core and Project Assets: completed (Renderer2D, assets, Scene/Entity, serialization and physics foundation).
- Phase 3 — Editor: core Editor, Inspector, hierarchy, viewport, Play Mode, Undo/Redo, multi-selection, themes/workspace foundations delivered; visual verification remains task/checklist-specific.
- Phase 4 — Game Systems: physics, joints, animation, audio, UI, input actions and optional Lua scripting foundation delivered.
- Phase 5 — Packaging and Quality: Windows export/runtime and Blank 2D / 2D Starter templates implemented; end-to-end exported-runtime verification remains pending. Profiler remains unstarted.
- Phase 6 — Extensibility and Studio Customization: Theme System and Studio Branding foundations delivered; remaining strategic extensions are frozen in [ideas.md](ideas.md).
- Phase 7 — Knowledge Hub: offline Documentation Center, catalog, contextual help and beginner guide foundations delivered; remaining Code Relationship Graph work is frozen in [ideas.md](ideas.md). Task-oriented documentation and runnable examples remain part of core product readiness.
- Frozen side-scope items: Code Relationship Graph expansion, Art Studio, multi-language scripting backends, Extension API/SDK and Custom Engine Distribution. See [ideas.md](ideas.md).
