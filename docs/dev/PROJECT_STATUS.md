# EMBER Engine — Internal Project Status

This is an internal handoff note. User-facing documentation is listed in [the Documentation Center catalog](../knowledge-hub/catalog.json).

## Current repository state

- Repository: [jonjud/ember](https://github.com/jonjud/ember)
- Active branch: [develop](https://github.com/jonjud/ember/tree/develop)
- Baseline reviewed for this documentation refresh: `735851bef70f043153b76b84024496c2f797cf5e`
- CI: [GitHub Actions runs](https://github.com/jonjud/ember/actions) — required Windows MSVC Debug and Release jobs.
- Project direction: C++20 is primary for Engine, Editor and native game code; Lua 5.5.1 is an optional embedded gameplay backend. The product remains 2D-first.

## Now

- Task 12 — documentation cleanup: concise status, dated changelog, accurate README, and a catalog-driven offline documentation bundle.
- Keep each task in its own PR. Do not merge PRs without maintainer approval.
- A task is complete only after Windows Debug and Release CI both finish successfully.

## Next

- Task 10 — verify and improve build/test target organization, compiler diagnostics, dependency pinning and CI coverage.
- Then continue in the approved task order: Tasks 7, 8 and 6; Task 9 and Task 4 require design approval before implementation; Tasks 13 and 5 follow; Task 3 depends on Tasks 4 and 9.
- Task 2 export/template smoke verification can proceed in parallel from Round C, but the maintainer must perform and record the manual Windows checklist.

## Blocked / maintainer verification

- Manual Windows verification remains required for creating/opening both project templates, Play Mode movement, exporting a project, and launching the export outside the Editor.
- Do not mark the export/template manual checklist complete until the maintainer confirms it.
- Task 9 and Task 4 are blocked at their required design-note approval gates.

## Known gaps

- The Code Relationship Graph is an Editor-side prototype. clangd is optional; semantic coverage, overload/declaration identity and complete project-wide relationships are not guaranteed.
- Native C++ game-code build workflow is not yet complete.
- Windows is the only platform currently covered by CI; do not advertise Linux/macOS support.
- Editor visual behavior across DPI settings and audio-device behavior require manual verification where applicable.

## Verification policy

CI success confirms the tested Windows build and automated tests only. It does not establish interactive Editor, export-on-another-machine, DPI, or physical audio-device verification. Record those separately and link the relevant checklist.
