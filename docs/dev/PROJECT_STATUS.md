# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in the Documentation Center catalog.

## Current repository state

- Repository: https://github.com/jonjud/ember
- Main integration branch: develop
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. EMBER remains 2D-first.
- Latest merged work: PR #114 — define the next Quiet Intelligence C++ context boundary, squash merge `acddfbb064e3ce1189182429b3b75fd41d5abefb`. Post-merge `develop` CI run [47645993643](https://github.com/jonjud/ember/actions/runs/47645993643) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- Previous merged work: PR #113 — connect Quiet Intelligence to the active Lua Script document context, squash merge `db566b914efcada8249214389e6145afd3dd90a9`; post-merge CI passed all three jobs.
- Previous merged work: PR #112 — integrate Quiet Intelligence suggestions into the Editor, squash merge `ad0152740e70a8ca78ecb6570beb037a124493f8`; post-merge CI passed all three jobs.
- Previous merged work: PR #111 — add the deterministic Quiet Intelligence suggestion model, squash merge `ebe81ceb0308bbd828a210343008b5e7099d166a`; post-merge CI passed all three jobs.
- Previous merged work: PR #108 — integrate bounded project include traversal into Graph Explorer, squash merge `7d73483d8937bb51c02b84d7883f37ee39187710`; post-merge CI passed all three jobs.
- Previous merged work: PR #103 — integrate direct include relationships into Graph Explorer, squash merge `f9eb516e12408ef48fdd8761ded076cd7ac9e867`. Post-merge `develop` CI run [47299385864](https://github.com/jonjud/ember/actions/runs/47299385864) passed on all three CI jobs.
- Previous merged work: PR #102 — add the Editor-only, configuration-aware include-edge data model, keeping include edges separate from symbol call/inheritance edges. Squash merge `779905ae0706103e383dedf87453db87303038ac`; post-merge `develop` CI run [47291844421](https://github.com/jonjud/ember/actions/runs/47291844421) passed on all three CI jobs.
- Previous merged work: PR #101 — bounded clangd `textDocument/documentLink` prototype, squash merge `698417f06140c28c28673e899c114b52edb535d2`. Post-merge `develop` CI run [47266855229](https://github.com/jonjud/ember/actions/runs/47266855229) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- Previous merged work: PR #95 — add optional clangd `textDocument/definition` lookup and retain validated LSP Location / LocationLink targets in the graph data model, squash merge `e17a29864a91765aa6f26634b506c2fa089f3cf9`. Post-merge `develop` CI run [47089390492](https://github.com/jonjud/ember/actions/runs/47089390492) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- Previous merged work: PR #94 — record real clangd integration validation, squash merge d732f64d44f1363b117aa2f62d7d06d42d93b78f. Post-merge `develop` CI run 47065912480 passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- Previous merged work: PR #90 — bundle the Top-down Arena learning project inside the Windows Editor tester ZIP, squash merge 2359a453c5ffd929846dcbb95986de193175aff3. PR CI passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- Previous delivery: PR #88 — first Windows Editor tester build, squash merge 472e4f26a9d6d4d1f2cc67bfd3763e07b8809787. The maintainer downloaded and manually exercised the Editor; basic Editor workflows and Lua Player movement were confirmed.
- Current direction: continue the existing core roadmap and tester acceptance work; schedule the dedicated Polishing UI/UX milestone at an appropriate stable point.

## Completed roadmap work

- Task 4 — rendering sort order, sprite flipping, sprite/physics origin alignment and Renderer2D Logger integration.
- Task 5 — EditorApplication decomposition size goal achieved. EditorApplication.cpp is 39,850 bytes; all 17 *Panel.cpp files are below 40 KB, with EditorViewportPanel.cpp largest at 38,212 bytes. This is source decomposition/maintainability work, not a reduction in compiled Editor binary size.
- Task 6 — scene runtime optimization and dynamic-body render interpolation.
- Task 7 — component callback exception handling.
- Task 8 — SceneSerializer hardening.
- Task 9 — Lua runtime APIs, source cache and diagnostics.
- Task 10 — build and CI hardening.
- Task 12 — documentation cleanup and catalog packaging.
- Task 13 — Editor theme palette foundations.

## Task 3 — Lua gameplay API and sample

Approved API design: TASK3_LUA_GAMEPLAY_API_DESIGN.md.

- Slice 1 (PR #83): per-Scene time context, ID-backed Entity facades, Scene lookup and hierarchy read access. Merged.
- Slice 2 (PR #84): Transform parity and safe physics queries. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 3 (PR #85): current-Entity AudioSource play/stop/status and validated UIButton click delivery to the owning script. Merged; Windows Debug, Windows Release and Linux Clang ASan + UBSan passed.
- Slice 4 (PR #86): experimental Top-down Arena project, six-Entity startup Scene, three Lua examples with asset metadata, Lua Gameplay API reference, guided walkthrough and Python structural validator. Merged. The sample remains experimental; the maintainer confirmed that Play Mode starts and the Player Lua script moves the Player after the Script component is assigned manually. Physics/collision, UI interaction, audio and standalone export remain unverified.
- Slice 5 (PR #87): automated export-package test and manual Windows standalone-runtime acceptance checklist. Merged. The automated test uses a fixture runtime and verifies package contents; it does not launch the GUI runtime.

Do not expose Lua VM types, raw Entity pointers, Box2D handles or structural Entity/Component mutation through this API. Keep the public ScriptRuntime boundary language-neutral and preserve script fault isolation.

## Current delivery — First Editor Tester Build

PR #88 merged the first Windows Editor tester package:

- [x] Build the EMBER Editor as a Windows .exe.
- [x] Stage SDL3 and SDL3_image DLLs beside the executable.
- [x] Stage the Thai font, font license, offline documentation, project license and third-party notices.
- [x] Validate required package files and documentation catalog pages in CI.
- [x] Upload a downloadable ZIP artifact from the Windows Release workflow.
- [x] Maintainer launched the downloaded Editor and confirmed basic Editor workflows.
- [ ] Verify first launch on a clean Windows machine without development tools installed.

The initial tester build did not include the Top-down Arena sample. PR #90 now packages it under `examples/Top-down Arena/` and extends CI validation to require the project, Scene, Lua scripts, asset metadata and README. See FIRST_EDITOR_TESTER_BUILD.md. The sample's Script components still require manual assignment in the current Scene format. The maintainer confirmed Player Lua movement works after manual Script assignment; this does not yet verify all sample features.

## Milestone — Polishing UI/UX

GitHub Issue #91 is the dedicated Polishing UI/UX milestone. It consolidates and expands the original tester feedback in Issue #89.

Scope:
- Improve visual clarity, typography, selected/highlight states, spacing and DPI behavior.
- Add familiar context menus and panel focus/maximize interactions.
- Establish a useful default dock/tab layout while preserving user customization.
- Add open-script tabs beside the code editor.
- Clearly separate Editing and Play Mode, including input routing and return-to-editing behavior.
- Improve first-time onboarding and make sample projects runnable with minimal setup.
- Investigate single-EXE distribution or a cleaner app-like package without removing required dependencies, assets, licenses or documentation.

Acceptance criteria and sequencing are tracked in Issue #91. Schedule this as a dedicated future milestone after current core roadmap and sample/runtime verification work reaches a stable point. Implement it as small, independently reviewable PRs rather than a wholesale UI rewrite.

## UX feedback source

GitHub Issue #89 preserves the original tester observations. Keep it linked to Milestone Issue #91; do not lose the individual feedback while planning the milestone.

## Manual verification still required

- [x] Top-down Arena Editor Play Mode starts and Player Lua movement works after manually attaching the Script component (maintainer test, 2026-12-03).
- [ ] Top-down Arena physics/collision, UI interaction and audio acceptance (see TOPDOWN_ARENA.md).
- [ ] Top-down Arena Windows export and standalone runtime launch (see TASK3_TOPDOWN_ARENA_EXPORT_VERIFICATION.md).
- [ ] Creating and opening both project templates.
- [ ] Play Mode movement and interaction.
- [ ] Exporting a project and launching the export outside the Editor.
- [ ] Editor visual behavior across DPI settings.
- [ ] Physical audio-device behavior where applicable.
- [ ] First Editor Tester Build clean-machine launch verification.

Do not mark these complete until the maintainer confirms them.

## Latest graph investigation

- PR #99 merged as `b7292c493063ef80eda54e71bd7196f765d53fbe`; post-merge `develop` CI run [47135972722](https://github.com/jonjud/ember/actions/runs/47135972722) passed on all three CI jobs.
- PR #100 merged as `1e3e53fc5849479c46dac44629ad04798f2c5551`; post-merge `develop` CI run [47229212545](https://github.com/jonjud/ember/actions/runs/47229212545) passed on all three jobs.
- Include/dependency investigation: clangd LSP document links are a bounded per-document evidence source, not a documented bulk include-graph API. Clang `PPCallbacks::InclusionDirective` remains stronger but requires an optional Clang/LLVM-linked helper; depfiles and P1689 remain distinct relationship types. See `INCLUDE_DEPENDENCY_GRAPH_DESIGN.md`.
- PR #101 implemented and validated document-link requests against real clangd fixtures, including configuration-dependent resolution. Post-merge `develop` CI run [47266855229](https://github.com/jonjud/ember/actions/runs/47266855229) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.
- PR #102 adds the first separate include-edge model: file URI endpoints, source range, clangd provenance, opaque compile-context identity, per-context coverage and unresolved-link counts. It does not infer system/project classification or add traversal.
- PR #103 integrates direct include relationships into Graph Explorer as a separate relationship section for the active translation unit.
- PR #106 adds the bounded breadth-first include traversal controller behind a narrow document-link source interface. It enforces workspace-root containment, sequential requests, compile-context/session binding, cancellation and fixed document/link/time budgets.
- PR #108 connects explicit start/cancel/progress/summary UI to Graph Explorer; PR #109 validates nested project traversal against real clangd. Post-merge `develop` CI run [47524470246](https://github.com/jonjud/ember/actions/runs/47524470246) passed all three jobs.
- Code Intelligence direction is now Context-Aware Developer Assistance: start with Quiet Intelligence (A), progress to opt-in Active Intelligence (B), and only later consider opt-in Adaptive Intelligence (C). No LLM dependency, autonomous edits or heavyweight whole-program analysis is planned. See [CODE_INTELLIGENCE_VISION.md](CODE_INTELLIGENCE_VISION.md).
- PR #113 adds the first active-document context slice to Script Source Editor: cursor line/column capture, a deterministic validation suggestion for dirty Lua source, explicit Validate/Dismiss actions and focused model tests. This is intentionally limited to the built-in Script editor; C++ document/caret-to-clangd integration remains future work.
- PR #115 adds Include-aware Quiet Intelligence v1: it consumes only complete include edges already held by CodeGraphDataModel in the current compile context, presents at most one dismissible related-file suggestion with both endpoints/range/context evidence, and reuses the Graph Explorer file-opening action. No new LSP request, traversal, project scan or Engine Runtime dependency is introduced.
- PR #115 adds one C++ related-file suggestion from complete include edges already loaded in CodeGraphDataModel and matching compile context. It preserves including/target URIs, include source range and compile-context evidence; navigation is explicit and reuses Graph Explorer's existing SDL URL-opening path. Partial/unresolved/mismatched evidence is suppressed; no LSP request or traversal is initiated.

## Known gaps

- The Code Relationship Graph remains Editor-side and query-driven; it is not a complete semantic index. PRs #108–#109 completed bounded include traversal UI and real-clangd nested-project integration. Remaining acceptance work is maintainer visual verification in Dark/Light themes and multiple DPI scales (see `CODE_GRAPH_UI_VERIFICATION.md`). Composition/ownership edges and cross-revision stable symbol identity are deliberately deferred: current LSP evidence does not establish ownership semantics or portable persistent IDs.
- Native C++ game-code build workflow is not yet complete.
- Profiler and EMBER Art Studio are not yet implemented.
- CI currently covers Windows Debug, Windows Release and Linux Clang ASan + UBSan. Do not advertise untested platforms.

## Verification policy

CI success confirms only the tested build and automated tests. It does not establish interactive Editor behavior, export-on-another-machine, DPI behavior, physical audio-device behavior, or clean-machine packaging. Record those separately and link the relevant checklist.
