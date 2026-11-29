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
