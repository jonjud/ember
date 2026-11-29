# EMBER Editor Workspace and UI Infrastructure

This document records the Editor workspace behavior introduced in the 2026-11-29 workspace-hardening milestone.

## SDL file-dialog thread boundary

SDL file dialogs are asynchronous. Their callbacks must not mutate Editor state, write Editor status, or perform project/theme operations.

The callbacks for Open Project, Import Theme, Export Theme and Export Studio Branding only copy the selected UTF-8 path (or cancellation) into a PendingDialogResult and append it to a queue protected by m_dialogResultMutex. The Editor main loop drains the queue in ProcessPendingDialogResults() after event processing. File reads/writes, project opening, theme changes, logging and status updates happen there on the main thread.

This boundary keeps Editor state and ImGui-facing data single-thread-owned while still allowing SDL to complete dialogs asynchronously.

## Studio Branding modal lifetime

m_openStudioBrandingPopup is a one-shot request flag. DrawStudioBrandingModal() consumes it to call ImGui::OpenPopup() once, then calls ImGui::BeginPopupModal() on every frame. The modal is no longer tied to a flag that causes BeginPopupModal() to be skipped on later frames.

## Bundled Thai font and DPI scaling

The Editor bundles **Noto Sans Thai** from the Noto Project Authors under the SIL Open Font License 1.1. The font and full license are stored at:

- assets/fonts/NotoSansThai-VF.ttf
- assets/fonts/OFL-NotoSansThai.txt

CMake copies both files into the Editor output's fonts/ directory. The Editor loads the bundled font from beside its executable and uses the Thai glyph range. It reads SDL_GetWindowDisplayScale() at startup, scales font and style metrics, and checks the window display scale during rendering so font scale and layout metrics update when the window moves between displays with different DPI settings.

The fallback ImGui font is retained if the bundled file cannot be loaded; the Editor logs a warning.

## Dockable workspace

Dear ImGui is pinned to the v1.91.9b-docking release. The Editor enables docking and hosts a DockSpace beneath the main menu. The initial layout places Scene Hierarchy and Asset Browser on the left, Inspector on the right, 2D Viewport in the center, and Input Settings, Project Settings and Console in the lower dock group.

Dock layout persistence uses ImGui's normal settings file. **Window → Reset Layout** rebuilds the default dock tree. The status message is displayed in a fixed bottom status bar outside the dock host.

## Theme palette and spacing

EditorThemePalette now owns the fixed semantic colors used by the viewport and Editor diagnostics, including grid/axis colors, missing-texture feedback, entity selection outlines, UI preview outlines, physics debug shapes and transform gizmos. Dynamic Entity/UI colors that come from serialized component data remain data-driven rather than theme colors.

The palette also owns ImGui layout metrics: rounding, border sizes, window/frame padding, item spacing, inner spacing, indentation, scrollbar size and grab size. ApplyEditorTheme() applies these metrics using the current DPI scale.

.embertheme exports include the expanded color palette and a metrics object. Older schema-v1 theme files that contain the original color set and no metrics remain importable; missing newer semantic colors and metrics are filled from the matching built-in Dark/Light baseline. Invalid color channels or invalid metrics are rejected.

## Console

The separate Log and Script Diagnostics windows are combined into one dockable **Console** window with tabs:

- **Log** retains severity filtering, text filtering and Clear.
- **Script Diagnostics** retains Play Mode runtime-instance counts and script diagnostic messages.

Use **Window → Console** to show or hide the Console window.

## Verification notes

Windows Debug and Release CI validates configuration, compilation and automated tests. CI does not replace visual verification of docking behavior, DPI transitions, Thai glyph rendering or the final window layout on a real Windows desktop.
