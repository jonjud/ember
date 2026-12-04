# Include and Dependency Graph — Investigation Note

**Status:** Investigation and bounded document-link prototype complete; Editor-side include data model is in progress.  
**Scope:** Editor-side Code Relationship Graph only. No Engine/runtime API or serialized project-format changes.

## Decision summary

EMBER should distinguish at least three different relationships instead of combining them into one generic “dependency” edge:

1. **Direct include:** a source file contains an include/import directive that the selected compiler configuration resolves to another file.
2. **Translation-unit dependency:** a translation unit's preprocessor/build dependency set contains a file, possibly transitively. This does not identify the parent header or the include-site location.
3. **Build-target dependency:** one CMake target depends on another target. This is a build-system relationship, not a C++ include relationship.

The first useful graph slice should be a bounded experiment with clangd's standard LSP `textDocument/documentLink` request. It is already architecturally compatible with EMBER's optional external clangd process and avoids adding LLVM libraries to the Editor. Do not assume this request is a complete include-graph API: validate real results first, per file, with explicit coverage.

## Evidence and limitations

### clangd / LSP

- clangd advertises an LSP document-link provider. Its server implementation handles document-link requests by obtaining the AST for the requested open file and calling its document-link collector. This makes it a plausible way to obtain resolved links from one document at a time, but it is not a bulk project-graph export.
- The clangd implementation exposes document links as a range and target URI. EMBER must verify with the supported clangd version that include directives are returned consistently, that targets are resolved as expected, and how unresolved or inactive conditional includes behave.
- clangd's Include Cleaner is a symbol-usage diagnostic feature. It answers whether included headers appear to provide symbols used by a file; it is not a complete include-edge API and must not be repurposed as one.
- clangd's internal index has an include-graph representation with direct includes, but that is an implementation detail rather than a documented LSP bulk-export contract. Do not parse private index shards or couple EMBER to clangd's internal serialization.

**Implication:** document links are the lowest-cost first experiment, not yet a proven production source. Query one opened document, record per-document coverage, and only recurse into explicitly resolved project-owned targets under a bounded work budget. Never label a partially traversed graph complete.

### Clang frontend / preprocessing

Clang's `PPCallbacks::InclusionDirective` is the strongest documented source for direct include edges when EMBER controls the Clang frontend invocation. The callback supplies the directive location and spelling, whether it used angle brackets, the resolved file entry when found, search path, relative path and file classification (user/system).

This can preserve the actual including file → resolved target relationship and the include-site location under a specific compile command. However, using it means building an optional helper against Clang/LLVM development libraries and matching its frontend behavior to the project's compiler arguments. That is a materially heavier dependency and distribution decision than launching clangd as an optional external process.

### clang-scan-deps and compiler depfiles

- clang-scan-deps can produce Make-compatible dependency output, including header dependencies when the compiler command requests a dependency file. A conventional translation-unit depfile is a flattened set of prerequisites; it does not preserve every direct parent-header → child-header edge or the source location of each include directive.
- clang-scan-deps' P1689 output is documented for C++ named-module dependency discovery. It should not be treated as a general textual `#include` graph.
- These outputs may later support a separately named translation-unit dependency layer, but they are not a replacement for direct include edges.

### CMake build metadata

- `compile_commands.json` records compiler invocations and is useful for reproducing the parse configuration; it does not itself contain resolved include edges.
- CMake documents `CMAKE_EXPORT_COMPILE_COMMANDS` as implemented for Makefile and Ninja generators, and ignored by other generators. It also documents limitations with Unity builds. EMBER's Windows CI currently uses the Visual Studio generator while Linux CI uses Ninja, so the current Windows workflow cannot assume this file exists.
- CMake target-level dependencies, if later obtained through the File API codemodel, must be represented as build-target edges and kept distinct from file include edges.

## Recommended prototype

Create a small, isolated PR that:

1. Negotiates `textDocument/documentLink` capability and sends the request for an already-open fixture document.
2. Validates the response shape and records each link's source range and target URI without inventing a target symbol.
3. Uses a real clangd integration fixture containing a source file, nested project headers, a system include, a missing include and a conditional include. Verify exactly which cases clangd reports rather than assuming semantics.
4. Tests multiple translation units that use different preprocessor/include configurations, so the same spelled include resolving differently cannot be silently merged.
5. Tracks coverage and errors independently per document; tests unsupported capability, malformed responses, timeout, cancellation, missing target and partial traversal.
6. Keeps traversal optional, cancellable and bounded. Start with direct links for one opened document; only add recursive project-header traversal after the real-tool fixture proves its behavior.

Do not add Graph Explorer UI in this prototype. First establish the data contract and real-tool evidence.

## Prototype implementation

The Editor-side `ClangdSession` now negotiates `documentLinkProvider` and can request `textDocument/documentLink` for one explicitly opened file at a time. The request retains the queried document URI, response links and request error; it uses the existing bounded five-second request lifecycle and rejects malformed result shapes/ranges/targets. Concurrent document-link requests are rejected so one response cannot overwrite another document's coverage state.

The real-clangd fixture now includes direct project headers, a nested header, a system header, an unresolved include, an active/inactive conditional include, and two translation units that resolve the same include spelling through different include paths. A deterministic fake-server fixture covers valid results, malformed link items and timeout handling. The implementation is intentionally query-only: it does not create graph edges, recurse through headers, alter the graph model or add UI. PR #101 and post-merge `develop` CI run [47266855229](https://github.com/jonjud/ember/actions/runs/47266855229) passed on Windows Debug, Windows Release and Linux Clang ASan + UBSan. The Linux real-clangd fixture ran as part of CI; results validate the bounded fixture only, not project-wide completeness.

## Editor include data model slice

The follow-up model stores direct document-link observations separately from symbol call and inheritance edges. Each include edge retains the including-file URI, target-file URI, directive source range, clangd document-link provenance and an opaque compile-context ID supplied by the caller. Coverage and unresolved-link counts are tracked per document/context; an unresolved link or empty result forces Partial coverage and never creates a guessed target. Re-querying one context replaces only that context's previous edges. The model does not infer quoted/angled form, directive spelling, project-versus-system classification or an exact compiler-command fingerprint because the LSP document-link response does not provide those facts. PR #103 adds a bounded Graph Explorer view that queries the active translation unit and displays its direct include targets, per-context coverage and unresolved-link count. The UI context key combines the configured compilation-database path with the active translation-unit path; it is an opaque context identity, not a hash of compiler flags. It does not recurse or claim project-wide completeness.

## Relationship data rules

A future direct-include edge should carry, at minimum:

- including-file URI and resolved target-file URI;
- include-site range and original directive spelling;
- directive form (`#include`, `#import`, or supported import form) and quoted/angled form where available;
- user/project/system classification when provided;
- provenance identifying the exact provider and version;
- translation-unit / compile-context;
- per-document or per-translation-unit coverage and diagnostic state.

The same file pair may differ across compile commands, macro definitions, include paths, generated files and platform configurations. Do not collapse configuration-specific observations into one unconditional edge. Unresolved directives should be diagnostics/partial coverage, not fabricated edges. System headers should be filterable in the UI but must not be silently counted as project files.

## Explicit non-goals

- No filename-based, directory-based or raw-text heuristic edges presented as compiler-confirmed.
- No claim that one translation unit's transitive depfile is a direct include graph.
- No claim that clangd's background index is complete merely because indexing reports completion.
- No mandatory clangd, LLVM or Clang dependency for Engine/runtime startup or distribution.
- No changes to Engine public APIs, runtime behavior, project serialization or the existing call/inheritance edge semantics.

## References

- [clangd protocol implementation and document-link handling](https://github.com/llvm/llvm-project/blob/main/clang-tools-extra/clangd/ClangdServer.cpp)
- [clangd DocumentLink structure](https://clang.llvm.org/extra/doxygen/structclang_1_1clangd_1_1DocumentLink.html)
- [clangd Include Cleaner design](https://clangd.llvm.org/design/include-cleaner)
- [Clang PPCallbacks::InclusionDirective](https://clang.llvm.org/doxygen/classclang_1_1PPCallbacks.html)
- [Clang Standard C++ Modules / clang-scan-deps](https://clang.llvm.org/docs/StandardCPlusPlusModules.html)
- [CMake CMAKE_EXPORT_COMPILE_COMMANDS](https://cmake.org/cmake/help/latest/variable/CMAKE_EXPORT_COMPILE_COMMANDS.html)
