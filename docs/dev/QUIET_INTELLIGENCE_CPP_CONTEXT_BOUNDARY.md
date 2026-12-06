# Quiet Intelligence — C++ Context Boundary

## Purpose

Define the next safe C++-oriented Quiet Intelligence increment after the Lua Script Source Editor context slice (PR #113). The goal is to reuse facts EMBER already has without pretending that Graph Explorer's query position is an editor caret.

## Current capability boundary

- EMBER has a built-in text editor for Script assets (currently Lua), which captures a real caret position and dirty/validation state.
- C++ source navigation and semantic queries are provided by optional clangd through Graph Explorer.
- Graph Explorer's line and character inputs are explicit query coordinates. They are not a caret owned by a C++ source editor.
- There is currently no built-in C++ source editor or active C++ document lifecycle from which Quiet Intelligence can truthfully obtain a live caret, selection, dirty state or open-document identity.

Therefore, do not label Graph Explorer query coordinates as an active C++ editor caret, and do not add a fake active-document abstraction that simply mirrors the translation unit.

## Next implementation slice

Use the selected compiler-backed symbol and the already-loaded include graph as a bounded source of related-file context for Quiet Intelligence.

The first increment should:

1. Accept only include edges already present in `CodeGraphDataModel`; it must not issue new LSP requests or traverse the project.
2. Keep include relationships separate from call and inheritance relationships.
3. Offer at most one concise related-file suggestion when a selected symbol's source URI is directly connected by a known include edge in the current compile context.
4. Preserve the exact including-file URI, target-file URI, include source range and compile-context identity as evidence.
5. Suppress the suggestion when the relationship is unresolved, belongs to another compile context, has invalid evidence, or has been dismissed.
6. Require an explicit user action before navigating or querying anything.
7. Explain that the suggestion is based on an already-observed include relationship, not proof that the included file defines or owns the selected symbol.

The UI action should reuse an existing, verified Graph Explorer navigation path if one exists. If no safe navigation path exists, the first PR should remain model-and-test only rather than inventing a host action.

## Follow-up: real C++ active-document context

A future C++ caret-aware slice requires a real source-document surface or an explicitly integrated external-editor context provider. That work must define:

- document URI and lifecycle (open, change, close);
- caret and selection coordinates from the actual editing surface;
- dirty/version state so stale clangd results are not presented as current;
- synchronization between document text versions and clangd;
- graceful behavior when clangd is unavailable.

Do not implement a full C++ editor as an accidental prerequisite for Quiet Intelligence. Keep this boundary explicit and revisit it when the Editor's code-editing direction is decided.

## Constraints

- No LLM, cloud service, network AI or autonomous edits.
- No whole-project scan, implicit traversal or background LSP request.
- clangd remains optional.
- All suggestions are dismissible, bounded and evidence-linked.
- Keep the feature in Editor-side modules; do not add Engine Runtime dependencies.
- Keep the Lua active-document validation slice intact and independent.

## Acceptance

- Unit tests cover direct include matches, unrelated files, compile-context mismatch, invalid/missing ranges, unresolved/partial evidence and dismissal.
- Tests prove evaluation is deterministic and performs no I/O or LSP request.
- The UI does not claim a C++ caret exists until a real C++ document provider supplies it.
