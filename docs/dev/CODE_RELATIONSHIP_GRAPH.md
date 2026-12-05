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
APIs. It supports call edges, definition-location records and direct inheritance
edges. Include/dependency and composition/ownership relationships remain future
work; the graph is query-driven rather than a complete project-wide index.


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

A real-clangd fixture declares a function in a header included by a translation
unit and verifies that a definition query from the header resolves into the source
file. PR #95 added the session and data-model boundary; PR #96 added definition
display and source-file navigation in Graph Explorer.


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

## Compiler-aware inheritance relationships (PR #98 — merged)

The optional clangd session now supports direct type-hierarchy queries when the
server advertises `typeHierarchyProvider`. EMBER prepares a selected type and
requests its direct supertypes and subtypes, preserving the complete LSP
TypeHierarchyItem (including opaque server data) for follow-up requests.

The Editor-side graph model stores inheritance edges as a distinct relationship
kind with `ClangdTypeHierarchy` provenance. Base and derived query coverage is
tracked independently per symbol, including partial/error outcomes. The
Graph Explorer displays the direct base/derived relationships without mixing
them with call edges or inferring relationships from names or source text.

PR #98 was squash-merged as
`777be5d063ccc791006a568871e1f5ff36cbe43f`. PR CI run
[47118556044](https://github.com/jonjud/ember/actions/runs/47118556044) and
post-merge `develop` CI run
[47125498650](https://github.com/jonjud/ember/actions/runs/47125498650)
passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.

The automated tests include deterministic fake-server protocol/model coverage
and a real-clangd fixture with Animal, Dog and Cat. Maintainer visual
verification of the Graph Explorer's inheritance presentation across themes
and DPI settings remains outstanding. This slice only queries direct
relationships; it does not provide bulk project indexing or stable
cross-revision symbol identity.

## Next investigation: include and dependency relationships

Before implementing include/dependency edges, verify which trustworthy source
should define each relationship: compiler/build metadata, clangd/LSP capability,
or a dedicated optional indexing step. LSP type hierarchy must not be treated
as evidence for include relationships. Keep any new edge kind provenance-tagged,
query/coverage-aware and isolated from Engine/runtime APIs. Composition and
ownership relationships remain a separate follow-up and must not be guessed
from naming conventions.


## Include/dependency investigation outcome

The investigation is recorded in [INCLUDE_DEPENDENCY_GRAPH_DESIGN.md](INCLUDE_DEPENDENCY_GRAPH_DESIGN.md). The recommended first experiment is the standard LSP `textDocument/documentLink` request against real clangd, one opened document at a time. clangd's document-link implementation is AST-backed and returns document links, but this is not a bulk project-wide graph contract; verify exact include behavior and partial coverage with a real integration fixture before modeling edges.

Clang `PPCallbacks::InclusionDirective` remains the strongest direct-include evidence source if the LSP experiment is insufficient, but requires an optional Clang/LLVM-linked helper and exact compile-command handling. clang-scan-deps depfiles provide flattened translation-unit prerequisites, while P1689 is for named C++ modules; neither should be mislabeled as direct header-to-header edges. CMake compile commands are build metadata only and are ignored by Visual Studio generators, which matters because Windows CI uses Visual Studio.

The first document-link prototype is implemented in `ClangdSession` and was merged in PR #101. Its real-clangd fixture covers nested/project/system/missing/conditional includes and two compile configurations that resolve the same include spelling differently. PR #101 and post-merge `develop` CI run [47266855229](https://github.com/jonjud/ember/actions/runs/47266855229) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan.

The next slice adds a separate Editor-only include-edge data model. It retains including/target file URIs, directive range, clangd document-link provenance and an opaque caller-provided compile-context. Coverage and unresolved-link counts are tracked per context; unresolved targets and empty results force Partial coverage and do not create edges. Re-querying a context replaces only its own edges. This model does not infer directive spelling, quote/angle form or project/system classification. PR #103 adds a bounded Graph Explorer section that queries the active translation unit and displays resolved include targets separately from call/inheritance edges, along with per-context coverage and unresolved-link counts. The UI context key combines the configured compilation-database path with the active translation-unit path; it is opaque and is not claimed to be an exact compiler-command fingerprint. No recursive traversal or project-wide completeness claim is added.


## Integrated bounded include traversal and graph status (PRs #108–#109)

The bounded project include traversal is now integrated into Graph Explorer.
The panel exposes an explicit **Traverse Project Includes** action and
**Cancel Traversal**, and reports the traversal state, visited/queued document
counts, observed links, policy skips and a human-readable partial/failure
reason. Results are added to the existing include-edge model with per-document
coverage. The scan remains opt-in and bounded to the workspace and the
configured compile context; it is not a complete project dependency index.

PR #108 integrated the controller and UI. PR #109 added a real-clangd nested
project integration fixture that exercises traversal and verifies that
translation-unit and nested-header include edges are retained. The Windows
short-path/canonical-path mismatch in the fixture is handled by resolving
decoded file URIs against equivalent filesystem paths. PR #109 was squash
merged as
`c610f51a5d725abda29beb0bd5cf0bf7d8fa2f94`; post-merge `develop` CI run
[47524470246](https://github.com/jonjud/ember/actions/runs/47524470246)
passed Windows Debug, Windows Release and Linux Clang ASan + UBSan.

### Relationship scope decisions

**Composition and ownership — deferred.** The standard LSP capabilities used
by this graph provide calls, definitions, type hierarchy and document links;
they do not provide a portable, authoritative C++ ownership/composition
relationship. A member field or pointer/reference alone cannot prove whether
it owns, borrows, shares or merely observes another object. Inferring that
from names, field types or syntax would create misleading edges. Revisit only
when a concrete navigation use case and an explicit evidence source exist
(for example, a future optional AST-backed provider with clearly defined
ownership semantics). Do not add heuristic ownership edges.

**Cross-revision stable symbol identity — deferred.** Current node IDs are
derived from URI, selection range, symbol kind and name. They are suitable
for merging repeated observations within the current source snapshot, but
they can change when code is edited or moved. LSP does not promise a
cross-revision stable identifier, and clangd's opaque item data is not a
portable persistence contract. The graph currently needs navigation and
query-local merging, not durable identity across revisions. Keep identity
snapshot/session-scoped; revisit only if a user-facing feature such as
cross-revision graph history or persistent graph caching requires it.

### Remaining acceptance check

Automated coverage and CI are complete for the implemented graph slices, but
CI cannot verify visual presentation. Maintainer verification of inheritance
edges, include traversal status/results and canvas interaction in Dark and
Light themes at multiple DPI scales remains open. Use
[CODE_GRAPH_UI_VERIFICATION.md](CODE_GRAPH_UI_VERIFICATION.md); do not mark
this visual check complete until it has been exercised in the Editor.
