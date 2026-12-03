# First Windows Editor Tester Build

This package is the first distributable EMBER Editor build for hands-on testing. It is separate from a game's exported `ember_runtime.exe`.

## Download

After the Windows Release job passes, open the successful GitHub Actions run for the commit and download the artifact named `EMBER-Editor-Windows-x64-<commit>`. Extract the ZIP to a writable folder. Keep the directory structure intact.

## Included files

- `ember.exe` — EMBER Editor
- `SDL3.dll` and `SDL3_image.dll` — required SDL runtime libraries
- `fonts/` — Noto Sans Thai font and OFL license
- `documentation/` — offline Documentation Center catalog and its registered pages
- `examples/Top-down Arena/` — complete sample project, Scene, Lua scripts, asset metadata and setup guide
- `LICENSE`, `THIRD_PARTY_NOTICES.md` — project and third-party notices
- `BUILD_INFO.txt` — source commit used for the build

The CI package validator checks every required file and verifies that every page registered in the offline documentation catalog is present. It does not prove that the GUI launches on a clean machine.

## First-run checklist

- [ ] Extract the ZIP to a normal writable folder (not inside Program Files for this first test).
- [ ] Launch `ember.exe` without Visual Studio, CMake, Git or a development environment installed.
- [ ] Confirm the Editor window opens without a missing-DLL dialog.
- [ ] Confirm Thai text renders correctly in menus, panels and documentation.
- [ ] Open the Documentation Center and navigate to several pages.
- [ ] Create a Blank 2D project in a writable folder.
- [ ] Close and reopen the Editor; open the created project.
- [ ] Open `examples/Top-down Arena/project.emberproject` from the extracted package.
- [ ] Follow the bundled README to attach `player.lua` to Player and `target.lua` to Target; the current Scene format does not yet serialize these Script components.
- [ ] Enter Play Mode and confirm Player movement with WASD; record any asset or script diagnostics.
- [ ] Test physics, interaction and standalone export separately; these are not implied by the movement check.
- [ ] Record Windows edition/version, package commit from BUILD_INFO.txt, exact steps, expected/observed behavior, and attach screenshots or logs.

## Known limits

- This is an early tester build, not a production release.
- CI validates build, tests, installed files and documentation completeness. A human still needs to confirm first launch on a clean Windows machine and interactive Editor behavior.
- The Top-down Arena sample remains experimental until its manual setup and Play Mode checklist is completed.
- Do not distribute modified or repackaged copies as official releases.
