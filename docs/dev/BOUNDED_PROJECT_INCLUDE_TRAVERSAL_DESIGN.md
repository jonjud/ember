# Bounded Project Include Traversal — Design

**Status:** Design proposal; no traversal behavior is implemented by this document.
**Scope:** Editor-only Code Relationship Graph. No Engine/runtime API or project serialization changes.

## Goal

Extend the existing direct-include view from one active translation unit to an explicitly requested, bounded view of reachable project files. The result must remain honest about partial coverage, configuration context and unresolved links. It must never imply that clangd's background index or a finite traversal is a complete build dependency graph.

## Evidence contract

The only accepted edge evidence in the first implementation is a validated `textDocument/documentLink` result from the configured clangd session for a specific open document. Each observation retains:

- including-document URI and resolved target URI;
- source range returned by clangd;
- clangd document-link provenance;
- opaque compile-context identity;
- per-document coverage and unresolved-link diagnostics.

Do not synthesize edges from filenames, directory layout, raw text, depfiles or clangd-private index files. Do not infer whether a target is project, system or generated code unless a separately validated source provides that classification.

## User interaction

Keep traversal opt-in. The user starts from the active translation unit and explicitly chooses **Scan Reachable Includes**. Show the selected translation unit and compile context before starting. Provide Cancel and a clear summary after completion:

- documents visited;
- resolved direct edges observed;
- unresolved links;
- documents skipped by policy or budget;
- documents whose request failed or timed out;
- overall coverage: Complete only when every eligible discovered document was queried successfully and no unresolved or budget-skipped work remains; otherwise Partial.

Do not auto-run traversal on project open or Editor startup.

## Bounded traversal algorithm

Use breadth-first traversal so shallow dependencies are discovered first and the UI can report deterministic progress.

1. Normalize the start document URI and bind the traversal to the current clangd session and opaque compile context.
2. Maintain a FIFO queue, a visited-document set and a per-document state map.
3. Query one document at a time through the existing bounded document-link request lifecycle. Do not issue concurrent document-link requests while the session exposes a single shared result slot.
4. Validate the response atomically. A malformed result marks that document Partial and contributes no guessed edges.
5. Store each valid direct link in the include-edge model with the current context. A resolved target may be queued only if it passes the eligibility policy below.
6. Deduplicate by normalized document URI within the traversal. Cycles therefore terminate naturally.
7. Stop when the queue is empty, the user cancels, the clangd session changes/exits, or any configured budget is reached.
8. Preserve successful results when a sibling document fails. Never clear unrelated compile contexts or existing symbol call/inheritance edges.

The first implementation should be sequential. Parallel requests are explicitly out of scope until request/result ownership is redesigned to prevent cross-document response attribution.

## Eligibility and safety

- Start only from the active translation unit selected by the user.
- Follow only resolved file URIs returned by clangd.
- Reject non-file URI schemes and malformed paths.
- Keep traversal within the configured project workspace root by default. A target outside that root is recorded as an external boundary/skip, not opened automatically.
- Do not assume a URI is safe merely because it was returned by the language server; normalize and validate it before queueing.
- Do not recursively traverse system or external dependencies in this first slice.
- Never read source files directly to guess additional include relationships.
- Do not invoke shell commands or construct process arguments from returned URI data.

The workspace-root policy must be explicit in the UI and tests. If the current project has no trustworthy workspace root, disable recursive traversal with an actionable explanation rather than silently scanning the filesystem.

## Resource budgets

The initial implementation should use conservative fixed defaults and expose the final limits in code/documentation, not as an unbounded user setting:

- maximum documents visited per scan: 256;
- maximum direct links retained per scan: 4,096;
- maximum elapsed scan time: 30 seconds;
- one in-flight document-link request at a time, retaining the existing per-request timeout.

Reaching any budget stops discovery and marks overall coverage Partial with a specific reason. Budget exhaustion must not discard valid edges already collected. Tests should use injectable smaller budgets to exercise every boundary deterministically.

## Cancellation and lifecycle

Cancellation must be cooperative between document requests. If a request is in flight, send the existing LSP cancellation notification where supported, complete that document as Partial, then stop queue processing. Also stop when the clangd session is replaced, the active project changes, the Editor closes the graph panel/session, or the process exits. A stale response must never be applied to a new session or context.

The scan state should distinguish Idle, Running, Cancelling, Complete, Partial and Failed. Progress should report visited/queued counts and the current document without claiming percentage completion unless a stable denominator exists.

## Coverage semantics

Coverage is per document and compile context, not global:

- **Complete:** the document-link request succeeded and returned a structurally valid response with no unresolved links.
- **Partial:** request failure, timeout, malformed result, unresolved link, policy boundary or budget stop affected the reachable scan.
- **Unqueried:** discovered but not yet requested, or not included because traversal stopped.

An empty valid response means only that clangd returned no document links for that document. It does not prove that the project has no dependencies or that the background index is complete.

A traversal may report **Complete within the declared policy and budget** only when its queue is exhausted and every eligible discovered document has Complete coverage. The UI must still label the result as a bounded reachable-include view, not a complete project dependency graph.

## Compile-context isolation

The same file may resolve includes differently under different translation-unit compile commands, macro definitions and include paths. Keep every traversal attached to the caller-supplied opaque compile-context ID. Never merge observations across contexts merely because their source/target URI pair matches. Re-querying one context may replace only that context's observations, following the existing data-model contract.

The current context key (compilation-database path plus active translation-unit path) is an opaque session key, not a compiler-command fingerprint. A future change may strengthen context identity, but this traversal must not claim exact compiler-command equivalence.

## Test plan

Use deterministic fake-server tests for:

- breadth-first ordering and stable deduplication;
- self-include and multi-file cycles;
- duplicate links and multiple targets;
- unresolved links and malformed response atomicity;
- request failure and timeout while preserving successful sibling results;
- cancellation before a request, between requests and during an in-flight request;
- session/project replacement and stale-response rejection;
- workspace-root containment, external targets and non-file URI schemes;
- each document/link/time budget boundary;
- separate compile contexts resolving the same include spelling differently;
- complete versus partial summary semantics, including an empty valid response.

Extend the real-clangd fixture only to confirm the behavior of the supported clangd version on a small nested project. Real-tool results validate that fixture, not universal or project-wide completeness.

## Delivery sequence

1. Implement a traversal controller independent of ImGui and clangd process classes, driven by a narrow document-link request interface.
2. Add deterministic controller tests and coverage-state tests.
3. Integrate explicit start/cancel/progress/summary UI into Graph Explorer.
4. Add real-clangd nested-project fixture coverage where supported.
5. Update user documentation and the project status handoff.

Keep each step reviewable. Do not combine this work with composition/ownership inference, bulk AST indexing, LLVM/Clang library dependencies or Engine/runtime changes.
