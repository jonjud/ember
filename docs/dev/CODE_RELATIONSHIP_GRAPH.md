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
- [x] Probe the LSP call-hierarchy request/response path with a deterministic fake-server fixture.
- [x] Validate real clangd incoming-call behavior for overloaded functions (PR #93).
- [ ] Validate real clangd definition lookup from a header declaration to its source definition (PR #95 integration fixture).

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
with the codec error rather than remaining pending until timeout.

### Real clangd integration validation (PR #93)

A Linux CI integration fixture now launches the installed clangd binary against
a small C++ project and verifies incoming-call hierarchy results for two
overloaded functions. The fixture confirms that each overload resolves to the
expected caller and that both overloads retain distinct `selectionRange` values
in the same source URI. The CI job installs clangd 18.1.3 and the post-merge
`develop` workflow passed on Windows Debug, Windows Release and Linux Clang
ASan + UBSan (run 47059425805).

The tested clangd build does not implement
`callHierarchy/outgoingCalls` (`-32601: method not found`), so the real-tool
fixture deliberately validates incoming calls rather than asserting unsupported
behavior. Outgoing-call handling remains covered by deterministic session/model
tests. This integration result validates real-tool interoperability for the
specific fixture; it does not prove complete project indexing, declaration /
definition identity, or cross-revision stable symbol IDs.


## Declaration-to-definition lookup

The optional clangd session now exposes the LSP `textDocument/definition`
request for a selected CallHierarchyItem. It uses the item's URI and
`selectionRange.start`, tracks completion and errors independently, applies
the same bounded request timeout/cancellation behavior as call hierarchy, and
normalizes a single Location or LocationLink into a result array. Capability
detection is explicit; unsupported servers do not block Editor startup.

The graph data model retains definition targets as location records associated
with the originating symbol. Both LSP Location (`uri` + `range`) and
LocationLink (`targetUri` + `targetRange` + `targetSelectionRange`) are
validated before any batch is committed. Repeated targets are deduplicated.
These are compiler-backed navigation locations, not cross-revision stable
symbol identities; the model does not fabricate a target symbol name or kind.

A real-clangd fixture now declares a function in a header included by a translation
unit and is intended to verify that a definition query from the header resolves
into the source file; this integration result remains pending CI. The Editor Graph Explorer has not yet been updated to render or
navigate these definition records; this slice establishes the session and data
model boundary first.


## Graph Explorer definition navigation (PR #96)

The Editor Graph Explorer now requests definition locations alongside incoming and
outgoing calls when a symbol is expanded. It stores the returned targets against
the selected symbol, displays target URI and source ranges, and offers an
**Open Definition File** action. Definition coverage is tracked per symbol so a
partial or failed query is not presented as complete. This remains location-based
navigation: it does not establish stable cross-revision symbol identity or a
complete project-wide definition index.

PR #96 was squash-merged as
`20fc1a0a396b1a53446233fdffd96ef072d13b49`. Post-merge CI run
[47104894301](https://github.com/jonjud/ember/actions/runs/47104894301)
passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.

## Compiler-aware inheritance relationships (PR #98 — implementation in progress)

The current feature branch adds optional LSP type-hierarchy support and direct
base/derived relationships to Graph Explorer.

Implementation scope:
- Detect the server's `typeHierarchyProvider` capability and request
  `textDocument/prepareTypeHierarchy`, `typeHierarchy/supertypes` and
  `typeHierarchy/subtypes` only when supported.
- Preserve the complete returned TypeHierarchyItem, including opaque server
  data, when issuing follow-up requests.
- Keep inheritance edges separate from call edges, with
  `ClangdTypeHierarchy` provenance and independent per-symbol base/derived
  coverage.
- Add deterministic fake-server coverage and a real-clangd fixture with
  Animal, Dog and Cat types.

CI verification and maintainer UI verification are pending. Do not mark this
slice complete until Windows Debug, Windows Release and Linux Clang ASan + UBSan
pass. The first slice remains limited to direct relationships; it does not add
bulk project indexing or stable cross-revision symbol identity.

The next semantic-coverage slice should investigate optional LSP type hierarchy
support and, only when the configured server advertises the capability, query
supertypes/subtypes for an explicitly selected class or interface.

Constraints for that slice:

- Keep all LSP/session and graph-model code Editor-side; do not add clangd or
  LLVM as an Engine/runtime dependency.
- Preserve opaque LSP item data when required for follow-up hierarchy requests.
- Represent inheritance as a distinct relationship kind with clangd provenance;
  do not overload call edges or infer inheritance from names/text.
- Track request completion, errors, timeout/cancellation and partial coverage
  independently from call-hierarchy and definition queries.
- Add deterministic fake-server tests first, then a real-clangd fixture for a
  small base/derived class pair. If the installed clangd does not advertise or
  implement the required requests, record the limitation and keep the feature
  unavailable rather than fabricating results.
- Keep the first slice limited to querying and displaying direct base/derived
  relationships. Multi-level project indexing and stable cross-revision symbol
  identity remain separate work.

This is a proposed follow-up, not an implemented capability. Confirm the
clangd capability and request behavior before committing to the UI shape.
