# Task 5 — Project Settings Boundary Design

## Context

The Editor's project configuration work is now split across several responsibilities:

- `ProjectConfigurationStore` already owns JSON parsing/serialization, schema migration, validation, atomic persistence, and project-relative path resolution.
- `EditorProjectSettingsPanel` owns the ImGui controls and clangd/compilation-database interaction.
- `EditorApplication` owns the active project configuration, fixed-size UI buffers, input map, custom input-action list, asset registry/import service, status messages, and the effects of applying settings.

The remaining `LoadInputSettings`, `SaveInputSettings`, and `SaveProjectSettings` methods mix these concerns. A broad "project manager" extraction would duplicate the existing store or incorrectly transfer live Editor state ownership.

## Proposed next slice

Introduce a small Editor-only `EditorProjectSettingsAdapter` (name may be adjusted during implementation) whose scope is limited to deterministic translation and validation between project configuration values and Editor-facing project-settings data.

The adapter should:

1. Convert persisted input-binding data into an `InputMap` plus the list of custom action names, preserving the default movement bindings when the configuration has no input-binding section.
2. Convert an `InputMap` and custom action names back into `ProjectConfiguration::inputBindings`, preserving empty custom actions.
3. Build a candidate `ProjectConfiguration` from the existing configuration and the current project-settings field values, without owning or mutating the Editor's live configuration.
4. Return structured validation outcomes for the project-relative asset, startup-scene, and compilation-database paths. Continue using `ProjectConfigurationStore` as the source of truth for path resolution and persistence; do not duplicate its JSON or schema logic.

## Explicit ownership boundaries

The adapter must not own:

- the active project file path or active `ProjectConfiguration`;
- the Editor's ImGui character buffers or status message;
- the live `InputMap` or custom input-action vector;
- `AssetRegistry` / `AssetImportService`;
- project switching, scene loading, clangd lifecycle, or UI callbacks.

`EditorApplication` remains responsible for committing the returned values and triggering side effects such as rebuilding asset services and refreshing assets.

## Compatibility requirements

- Missing project files remain a first-run case; malformed existing project files remain preserved and must continue to block saves.
- Existing input bindings, default movement actions, and custom actions with no keys must round-trip unchanged.
- Invalid scancodes continue to be ignored when constructing the live input map, with the existing user-visible warning behavior retained.
- Unsafe absolute or parent-traversing project paths must remain rejected.
- Saving remains atomic through `ProjectConfigurationStore::Save`.
- Project/scene state ownership and the existing open-project guard behavior must not change.

## Tests

Add focused tests for:

- default movement bindings when no persisted bindings are configured;
- configured movement and custom actions;
- custom actions with empty key lists;
- serialization of live bindings back to configuration;
- safe and unsafe project-relative paths;
- preservation of unrelated configuration fields when building a candidate.

Tests should avoid ImGui and SDL window/device initialization. Use the existing headless test conventions.

## Out of scope

- Extracting `OpenProjectFromPath` or changing project-switch sequencing.
- Moving active project/session ownership out of `EditorApplication`.
- Replacing or duplicating `ProjectConfigurationStore`.
- Refactoring clangd process/session management.
- Changing project file format or schema version.

## Acceptance criteria

The implementation is a narrow, behavior-preserving extraction with focused tests. `EditorApplication` remains the coordinator and owner of live state; the adapter is a stateless/testable boundary. If inspection shows the adapter would only forward calls or duplicate existing store behavior, stop and revise this design before implementation.
