# EMBER Knowledge Hub

This directory defines the first offline documentation bundle contract. The Editor can ship the Markdown source and its catalog beside the executable; the integrated viewer and search UI are follow-on milestones.

## Content layout

- `catalog.json` is the authoritative page index. Each page has a stable ID, title, relative Markdown path, navigation section, category, short summary, locale, Engine version and search tags.
- Navigation sections are Getting Started, Tutorials, Feature Guides, API Reference / Technical Reference, Troubleshooting, Release Notes and Example Projects. Verification checklists are separate. Empty sections stay visible so users can distinguish planned content from a loading failure.
- `../*.md` contains the current design references, guides and verification checklists.
- `templates/GUIDE_TEMPLATE.md` is the required starting point for task-oriented user guides.
- `templates/EXAMPLE_PROJECT_STANDARD.md` defines the acceptance criteria for runnable example projects.
- `../../examples/catalog.json` reserves a versioned index for runnable example projects. An empty list means no project is advertised as a runnable sample yet.

## Versioning and compatibility

The catalog's `engine_version` must match the CMake project version. A documentation bundle is selected by exact Engine version; future releases may add explicit compatibility ranges and migration notes. Never silently show documentation for a different Engine version.

Page IDs are stable identifiers and must not be derived from translated titles. Paths are relative to the repository's `docs/` directory, use forward slashes, and must resolve to Markdown files inside that directory. The validator rejects missing files, duplicate IDs/paths, unsupported categories and version mismatches.

## Offline distribution and documentation overrides

CMake copies the complete `docs/` tree beside the Editor executable under `documentation/`; the CMake install rules also install the Editor, documentation tree and bundled Thai font as one layout. The catalog and Markdown files therefore remain available without a network connection.

A studio or user may download a newer compatible documentation bundle separately and set `EMBER_DOCUMENTATION_PATH` to the directory containing its `knowledge-hub/catalog.json`. The Editor checks this override first, then the bundled `documentation/` directory, then the source-tree `docs/` fallback. Each candidate still passes the normal catalog, page-path and Engine-version validation; an invalid or missing override is skipped safely. The override is a local directory path: the Editor does not make network requests or execute downloaded content. A mismatched Engine version remains visible as a warning.

## Authoring rules

1. Write task-oriented guides around a user goal, not around source-file order.
2. State the supported Engine version and prerequisites.
3. Include numbered steps, expected results, recovery/troubleshooting notes and links to related pages.
4. Keep API facts consistent with source declarations; generated API metadata is a later step.
5. Add or update catalog metadata whenever a page is added, renamed or materially retargeted.
6. Do not mark an example runnable until its project exists and its validation is automated where feasible.

## Validation

Run `python tools/validate_documentation.py` from the repository root. The same validator is registered with CTest when a Python 3 interpreter is available.
\n## Editor viewer\n\nThe Editor opens **Help → Documentation Center** (also available under Window). Search matches page titles, summaries, categories, stable IDs and tags. The viewer groups pages into the Knowledge Hub taxonomy and shows empty sections explicitly. Search filters pages within their sections. Contextual help and true API reference pages remain follow-on work. The viewer loads the versioned catalog from the bundled offline documentation directory and does not make network requests.\n