# EMBER Ideas Backlog

> **Status: Frozen backlog.** These items are intentionally paused while core product readiness is prioritized. Existing Code Relationship Graph source code and tests remain in the repository; this document does not authorize further implementation. Revisit an item only after the maintainer explicitly reprioritizes it.

The following roadmap content is preserved verbatim so that freezing scope does not discard requirements or design context.

## Extensibility and Studio Customization (frozen)

## Phase 6 — Extensibility and Studio Customization (planned)
These are strategic goals after the core engine, scripting workflow and packaging are stable. They are intentionally not prerequisites for the current scripting milestone.

- [x] Theme System v1: centralized shared palette tokens and consistent Dark/Light styling across Editor panels, text, accents, borders, Inspector, Hierarchy and viewport (Windows CI #12, Debug + Release Success)
- [x] Theme persistence and exchange v1: persist built-in Dark/Light preference and import/export validated `.embertheme` files (schema v1, 38 palette colors, bounded file size and atomic save; Windows CI run 46228187551 Debug + Release Success)
- [x] Persist imported custom theme selection across Editor restarts: store a stable `custom-theme.embertheme` copy in the per-user Preferences directory, restore it on startup, and fall back to Dark with a warning when the stored theme is missing or invalid (Windows CI run 46229517980, Debug + Release Success)
- [x] Studio branding foundation and authoring v1: versioned executable-adjacent configuration, validated brand/theme/accent fields, Editor authoring dialog, validation and atomic JSON export (Windows CI tracked in PROJECT_STATUS.md; manual visual verification pending)
- [ ] Multi-language scripting backends: add optional languages behind the language-neutral ScriptRuntime API; C++20 remains the primary engine/native language
- [ ] Bundled scripting runtime distribution: supported language runtimes are packaged/managed by EMBER so end users do not install separate Extensions or runtimes
- [ ] Extension API / SDK: stable, versioned public interfaces for third-party modules, with compatibility and lifecycle rules
- [ ] Custom Engine Distribution: documented SDK/build workflow allowing studios to assemble branded EMBER-based engine distributions with selected modules and workflows

### Extensibility design constraints
- Preserve a small, stable C++ engine core and keep Editor-only systems out of runtime libraries.
- Keep scripting VM details private behind ScriptRuntime; language backends are optional and independently testable.
- Define API/ABI versioning, module compatibility, licensing, platform support and packaging before promising third-party binary extensions.
- Treat studio-specific engine distributions as a long-term capability, not a requirement for the first usable EMBER release.

## Code Relationship Graph (frozen)

### Code Intelligence and Relationship Graph
- [ ] Add a Code Relationship Graph inspired by knowledge-graph tools: navigate Classes, inheritance, includes/dependencies, composition/ownership and function call relationships.
- [x] Load and validate Clang `compile_commands.json` as compiler build metadata (not semantic relationships); Windows Debug + Release CI run [46255002122](https://github.com/jonjud/ember/actions/runs/46255002122) passed.
- [ ] Use compiler-aware indexing (Clang/AST and/or language-server data) for semantic relationships; label approximate text-derived relationships rather than presenting them as certain.
  - [x] Load compilation database, add bounded LSP framing/process adapter, discover optional clangd and configure its path in Editor Project Settings.
  - [x] Persist project-relative compile_commands.json selection and validate entries from Editor Project Settings (Windows CI passed).
  - [x] Launch clangd against the selected database, open a translation unit, capture LSP diagnostics and query prepare/incoming/outgoing call hierarchy (Windows Debug + Release CI run 46280274489 passed).
  - [x] Build a provenance-aware graph data model with stable symbol IDs, source ranges, directed call edges, deduplication and explicit query coverage; reject malformed call batches atomically (Windows CI run 46282245409 passed).
- [x] First graph canvas: render selected symbol, incoming/outgoing call nodes and directed edges; click nodes to inspect and open their source location (Windows CI run 46285782852 passed).
- [x] Add Graph Canvas pan/zoom: mouse-wheel zoom anchored at cursor, middle-mouse drag to pan, zoom buttons and Reset View.
- [x] Add multi-level graph expansion: query incoming/outgoing calls for the selected node and merge results without clearing existing nodes; lay out connected nodes by graph depth.
- [x] Add graph collapse controls and symbol filtering (Windows Debug + Release CI run 46291486740 passed).
- [x] Isolate incoming/outgoing call-hierarchy query errors and preserve successful sibling results (Windows Debug + Release CI run 46292884852 passed).
- [x] Add five-second request timeout, LSP cancellation notification and pending-request completion on unexpected clangd process exit (Windows Debug + Release CI run 46294619072 passed).
- [x] Complete pending requests on LSP transport read/framing failures; fake-server regression test verifies malformed-frame error propagation (Windows CI validation pending).
- [ ] Keep indexing incremental and cancellable; expose indexing status and avoid blocking normal Editor interaction.

### EMBER Art Studio (planned)

A built-in pixel-art and sprite-animation workspace inspired by the workflow of dedicated pixel-art editors. This is an original EMBER tool, not a copy of Aseprite's code, branding or proprietary assets.

- [ ] Define an Editor-integrated Art Studio document model and non-destructive save format.
- [ ] Pixel canvas foundation: configurable canvas size, zoom/pan, pixel grid, pencil, eraser, color picker, line, rectangle, ellipse and fill tools.
- [ ] Undo/Redo history with bounded memory and predictable stroke transactions.
- [ ] Layer management: create, rename, reorder, visibility, opacity and safe deletion.
- [ ] Palette workflow: indexed/custom palettes, color editing and reusable palette assets.
- [ ] Frame/timeline workflow: frame creation/duplication/reordering, playback FPS and animation preview.
- [ ] Onion skin and animation preview controls.
- [ ] Import/export PNG and sprite sheets with validated frame layout/metadata.
- [ ] Integrate exported sprite/animation assets with EMBER Asset Browser, import pipeline and SpriteAnimation2D workflow.
- [ ] Add task-oriented documentation and sample assets; test document parsing, editing operations, history and export in CI.

**Delivery order:** canvas + basic tools → history → layers/palettes → frames/timeline → onion skin → export → Engine integration. Keep Art Studio editor-only and keep its document model independent from runtime rendering APIs.

### Compiler-aware foundation and real-clangd follow-ups

### Code Relationship Graph — compiler-aware foundation
- [x] Add a validated loader for standard Clang `compile_commands.json` entries, preserving raw command or argument arrays and resolving relative paths.
- [x] Add isolated automated tests for valid entries, path resolution, optional output metadata and malformed input.
- [ ] Integrate Clang tooling/AST parsing; do not label compilation metadata as semantic relationships.
- [ ] Add stable symbol identities, source ranges and provenance-tagged semantic edges.

## 2026-11-30 — Optional real-clangd integration test

- [x] Add a separate CTest integration target that discovers clangd through `EMBER_CLANGD_PATH` or `PATH`.
- [x] Exercise the real LSP initialize handshake, translation-unit open, call-hierarchy preparation and outgoing-call resolution using a temporary two-function C++ fixture.
- [x] Return CTest skip code 77 with an actionable message when clangd is unavailable; clangd remains optional and is not fetched, bundled or linked into EMBER.
- [ ] Validate the integration test on a machine/CI runner with clangd installed; fake-server protocol tests remain the deterministic baseline when clangd is absent.
- [ ] Expand semantic graph coverage beyond call hierarchy: declarations/definitions, overload identity, inheritance, includes/dependencies and composition/ownership.

## EMBER Art Studio (frozen)

### EMBER Art Studio (planned)

A built-in pixel-art and sprite-animation workspace inspired by the workflow of dedicated pixel-art editors. This is an original EMBER tool, not a copy of Aseprite's code, branding or proprietary assets.

- [ ] Define an Editor-integrated Art Studio document model and non-destructive save format.
- [ ] Pixel canvas foundation: configurable canvas size, zoom/pan, pixel grid, pencil, eraser, color picker, line, rectangle, ellipse and fill tools.
- [ ] Undo/Redo history with bounded memory and predictable stroke transactions.
- [ ] Layer management: create, rename, reorder, visibility, opacity and safe deletion.
- [ ] Palette workflow: indexed/custom palettes, color editing and reusable palette assets.
- [ ] Frame/timeline workflow: frame creation/duplication/reordering, playback FPS and animation preview.
- [ ] Onion skin and animation preview controls.
- [ ] Import/export PNG and sprite sheets with validated frame layout/metadata.
- [ ] Integrate exported sprite/animation assets with EMBER Asset Browser, import pipeline and SpriteAnimation2D workflow.
- [ ] Add task-oriented documentation and sample assets; test document parsing, editing operations, history and export in CI.

**Delivery order:** canvas + basic tools → history → layers/palettes → frames/timeline → onion skin → export → Engine integration. Keep Art Studio editor-only and keep its document model independent from runtime rendering APIs.

## Scripting language policy (future direction)

## Scripting language policy
- C++20 is EMBER's primary and first-class implementation language for the Engine, Editor and native game code.
- Keep the Engine's public scripting host API language-neutral; never expose VM-specific types or pointers across it.
- Additional gameplay scripting languages may be supported through optional embedded runtimes. Their required runtime must be bundled/managed by EMBER so game users do not install separate Extensions or language runtimes.
- Prefer a built-in Editor workflow for selecting and using supported languages; extensions are not the required distribution mechanism for language support.
- A C++ development toolchain is still required to compile native C++ game code. The no-extra-install goal applies to end-user runtime setup and optional embedded scripting languages, not to removing the compiler requirement for C++ development.
- Do not select or add a concrete embedded language/runtime until its integration cost, licensing, platform support, debugging, packaging and API needs have been reviewed.

## Existing Code Relationship Graph design and implementation notes (preserved verbatim)

# Code Relationship Graph — Foundation

The Code Relationship Graph will help developers navigate from documentation and
Editor concepts to the C++ code that implements them. Its data must distinguish
compiler-confirmed relationships from approximate text-derived hints.

## First slice: compilation database ingestion

EMBER now has a small loader for the standard Clang
`compile_commands.json` format. It records one compilation command per
translation unit, resolves relative working directories against the database
location, resolves relative source files against each command's working
directory, and preserves either the original `arguments` array or raw
`command` string.

This is deliberately only build metadata. It does **not** parse C++,
identify declarations, infer call graphs, or claim that two symbols are
related. In particular, command strings are preserved rather than split with
platform-dependent shell rules.

## Planned compiler-aware stages

1. Load and validate compilation commands (implemented).
2. Discover an available Clang tooling integration and parse translation
   units using their exact compile arguments.
3. Produce stable symbol identities and source ranges from compiler AST data.
4. Add explicit semantic edges (declaration/definition, references, calls,
   inheritance) with provenance and parse diagnostics.
5. Connect documentation source links to graph nodes and expose navigation in
   the Editor.

Text search and heuristic relationships, if added later, must be marked
`approximate` and never mixed with compiler-confirmed semantic edges.


## Tooling evaluation: preferred first prototype

**Decision direction: prototype an external `clangd` process over Language Server Protocol (LSP), without adding LLVM/Clang as an EMBER build dependency.** This is a bounded investigation decision, not yet a commitment to ship or bundle clangd.

Why this is the preferred first experiment:

- clangd consumes the standard compilation database and uses the compile command to parse each translation unit. Its background index stores project-wide symbols, references and relations, with cached index shards.
- The LSP call-hierarchy workflow provides a prepare request followed by incoming/outgoing call queries. EMBER can translate these into graph edges while retaining source locations.
- Running clangd as a separate optional process isolates its version, memory use, startup failures and distribution from the Engine and Editor runtime.

Important constraints:

- LSP is query-oriented: call hierarchy starts from a known document position/item. It is not, by itself, a guaranteed bulk export of every symbol and every edge in the project.
- clangd's background index is asynchronous and may be incomplete while it is building. Reference results can also be limited by configuration. The graph must expose indexing/coverage state and preserve provenance rather than imply completeness.
- clangd must be treated as an optional tool capability. Missing executable, unsupported requests, parse errors, timeouts and partial results must not prevent the Editor or game runtime from starting.
- The current compilation-database loader preserves commands but does not guarantee that every CMake generator emits `compile_commands.json`. Validate the Windows Visual Studio generator and supported developer workflows before making the database mandatory.

### Prototype implementation progress

- [x] Add a transport-independent LSP message codec with incremental framing, byte-accurate Content-Length handling, multiple-message decoding, bounded header/body sizes and strict JSON-object validation.
- [x] Add automated coverage for chunk boundaries, coalesced messages, optional headers, malformed frames, size limits and recovery after reset.
- [x] Add a portable optional child-process adapter with redirected stdio, bounded shutdown and an initialize/capability-negotiation integration fixture.
- [x] Add optional clangd executable discovery: `EMBER_CLANGD_PATH` explicit file/directory override takes priority, then search `PATH`; report availability in the Editor log without blocking startup.
- [x] Add Editor Project Settings UI to view the discovered clangd executable and persist an optional project-level path override; environment override remains highest priority, followed by project setting and PATH discovery.
- [x] Add project-relative compilation database selection and Editor validation that reports the number of translation units; Windows CI pending.
- [x] Launch clangd from the validated database, initialize LSP asynchronously, open the first translation unit and collect `publishDiagnostics`; report waiting separately from an empty diagnostic list (Windows CI pending).
- [x] Probe the LSP call-hierarchy request/response path with a deterministic fake-server fixture; overload/declaration behavior from a real clangd binary remains an integration-validation item.

The first Editor integration is explicit and opt-in from Project Settings; it never blocks normal startup. The session is pumped incrementally from the Editor frame loop, and this slice opens only the first translation unit.

### Prototype acceptance criteria

1. Detect/configure an external clangd executable and communicate over stdio using LSP framing; never shell out through a command string assembled from untrusted project data.
2. Initialize the server, negotiate capabilities, open a representative EMBER translation unit and inspect diagnostics/progress.
3. Probe call-hierarchy support and verify incoming/outgoing edges against a small fixture with known calls, overloads and declarations/definitions.
4. Record stable identity, URI/range, edge kind, source location, tool version and confidence/provenance. Do not infer completeness from an empty response.
5. Exercise missing-tool, malformed-response, timeout, cancellation and partial-index behavior.
6. Keep clangd integration behind an Editor-side adapter; no clangd/LLVM types in public Engine/runtime APIs and no required runtime dependency.

If the prototype cannot provide reliable enough graph coverage, retain the compilation database foundation and reassess a dedicated LibTooling/clangd-indexer path as an optional offline indexing tool.

## Call hierarchy and graph data model

The optional clangd session negotiates LSP call-hierarchy capability and supports
asynchronous prepare, incoming-call and outgoing-call requests. This is a
query-oriented API, not a complete project-wide graph export.

The Editor-only `CodeGraphDataModel` converts LSP CallHierarchyItems into
nodes and call results into directed edges. It retains file URIs, symbol and
call-site ranges, and `ClangdCallHierarchy` provenance. Symbol IDs are
deterministic within the URI/range/kind/name tuple. Repeated symbols and edges
are merged. Incoming and outgoing query coverage is tracked separately as
Unqueried, Complete or Partial; an empty result alone does not prove indexing
is complete.

The model is independent of clangd process/session classes and Engine runtime
APIs. It does not yet provide class, inheritance, include, ownership or graph UI
relationships.


## First dockable Graph Explorer UI

The Editor now provides `Window → Code Relationship Graph`. It can query a symbol
at a 0-based line/character position in the first translation unit opened by
clangd, let the user choose among returned symbol candidates, and request
incoming and outgoing calls. The Explorer displays node metadata, call edges,
query coverage and a source-location action.

The graph canvas renders the selected symbol in the center, incoming callers
to the left and outgoing callees to the right, with directed arrows. Clicking
a node selects it for source inspection. This is a focused one-hop view, not
a whole-project graph: it does not yet support pan/zoom, multi-level expansion,
filtering, class/inheritance/include/ownership edges, or bulk indexing.

Windows Debug and Release CI passed in run
[46285782852](https://github.com/jonjud/ember/actions/runs/46285782852).
The initial UI commit required a follow-up CMake source-list fix to link
`CodeGraphDataModel.cpp` into `ember_editor`.


## Graph Canvas navigation: pan and zoom

The first canvas now supports viewport navigation without changing graph data or
node selection:

- Mouse wheel zooms between 35% and 250%, anchored at the cursor position.
- Middle-mouse dragging pans the canvas.
- Zoom - / Zoom + buttons provide step changes.
- Reset View restores 100% zoom and the original centered layout.
- Node geometry, edge thickness and arrowheads scale with the zoom level.

The canvas remains a one-hop graph view. Multi-level expansion/collapse and
symbol filtering are separate follow-up tasks. Windows Debug and Release CI
verification for this navigation slice is pending.


## Multi-level graph expansion

Selecting any node and choosing **Expand Selected Node** asks clangd for that
symbol's incoming and outgoing call relationships. Returned symbols and edges
are merged into the existing graph; previously loaded nodes are not cleared.
The canvas lays out connected nodes by breadth-first depth from the selected
symbol, preserving the incoming/outgoing side of the first relationship.

Incoming and outgoing requests are tracked independently. If either request
cannot be started or its result cannot be merged, the corresponding coverage
is marked partial rather than presenting the expansion as complete.

This remains a query-driven graph: it only contains relationships returned by
clangd for symbols the user explicitly expands. Collapse controls, symbol
filters and real-clangd integration validation remain future work.


## Query error isolation

Incoming and outgoing call-hierarchy requests retain independent error messages. A failed LSP response completes only its own request with an empty result and marks only that direction Partial; successful sibling requests remain Complete. The Editor displays each error beside coverage. A five-second per-request deadline now cancels stalled LSP requests and completes their direction as Partial. Unexpected clangd process exit also completes all outstanding requests with an error. Validation against a real clangd installation remains open.


## Background indexing progress and cancellation

The Editor advertises LSP work-done progress support, records the token supplied
by the server's `window/workDoneProgress/create` request, and consumes progress
notifications for that token. It does not assume a clangd-private token name. The session tracks Unknown, Indexing and
Complete states, the reported percentage and the latest message; the Editor
shows a progress bar while the background index is active. The progress stream
is optional, so an older or different language server may remain Unknown.

The **Cancel indexing** action stops the optional clangd process. This is an
intentional coarse-grained cancellation boundary: clangd exposes cancellation
for individual LSP requests, but not a portable request to cancel its entire
project-wide background-index queue. Stopping clangd therefore also ends
semantic queries until the user starts a new session. The Editor remains
responsive because indexing runs in the external process and is pumped
incrementally from the frame loop.

A deterministic fake-server test covers begin/report/end notifications. This
validates protocol handling, not real clangd performance or complete project
coverage.

## Request lifecycle and failure handling

Call-hierarchy requests have a bounded five-second deadline. On timeout,
EMBER sends the LSP cancellation notification and marks the affected query
complete with a direction-specific error. If clangd exits while a query is
pending, that query is also marked complete with an explicit process-exit
error. Transport read failures and malformed LSP framing drain pending
requests in the same way.

The deterministic fake-server tests cover timeout, unexpected process exit and
malformed LSP framing while a call-hierarchy request is pending. The malformed
frame test verifies that the session fails and the outstanding query completes
with the codec error rather than remaining pending until timeout. This is
session regression coverage, not proof that a real clangd binary or its
background index has been validated. Real-tool integration and
indexing-progress verification remain open.

