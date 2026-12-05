# Code Relationship Graph — UI Verification Checklist

**Purpose:** manual acceptance of the Graph Explorer presentation. Automated CI
does not validate ImGui rendering, theme contrast, mouse interaction or DPI
scaling.

**Build:** use the latest Windows Editor tester build from the successful
post-merge CI run for PR #109, or a fresh local Editor build from `develop`.
**Status:** Pending maintainer execution. Do not mark complete based on CI.

## Setup

- [ ] Open a C++ project with a valid compilation database and a reachable
      nested-header fixture.
- [ ] Configure the optional clangd executable in Project Settings and wait
      until the session is ready.
- [ ] Open **Window → Code Relationship Graph**.
- [ ] Repeat the checks below in Dark and Light themes.
- [ ] Repeat at 100%, 150% and 200% display scaling (restart/reopen the Editor
      if the platform requires it for the scale change).

## Graph and inheritance

- [ ] Query a known type and verify base/derived relationships are distinct
      from call relationships.
- [ ] Expand a node and confirm the graph remains readable and nodes are
      selectable.
- [ ] Verify inheritance edge styling and arrow direction are understandable.
- [ ] Verify definition targets and source-location actions remain readable.
- [ ] Verify node labels, selection highlight, filter, Expand All and Reset View.

## Include traversal

- [ ] Confirm the active translation unit and compile-context explanation are
      visible before scanning.
- [ ] Start **Traverse Project Includes** and confirm the UI reports Running.
- [ ] Confirm visited/queued counts and discovered links update without
      freezing the Editor.
- [ ] Cancel a scan and confirm it stops and reports a non-complete outcome.
- [ ] Run to completion on the nested fixture and verify the summary and
      nested-header edges are visible.
- [ ] Verify unresolved links, skipped external targets or budget limits are
      described as partial coverage rather than complete coverage.
- [ ] Confirm a second scan does not duplicate visible edges or erase unrelated
      call/inheritance relationships.

## Canvas interaction and readability

- [ ] Mouse-wheel zoom is anchored around the cursor and remains within limits.
- [ ] Middle-mouse drag pans the canvas.
- [ ] Zoom buttons and Reset View work.
- [ ] Symbol filtering and Expand All remain usable at each DPI scale.
- [ ] Text, buttons, status messages and source paths are not clipped or
      overlapping; long paths wrap or remain navigable.
- [ ] Dark and Light themes both provide sufficient contrast for canvas,
      nodes, selected nodes, edges and disabled controls.

## Record result

- Tester:
- OS / display scale:
- Theme:
- Build / commit:
- Result: Pending / Pass / Needs Fix
- Notes / screenshots:
