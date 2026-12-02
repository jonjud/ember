#include "Editor/EditorApplication.hpp"
#include "Editor/EditorMenuBarPanel.hpp"
#include "Editor/EditorThemePreferences.hpp"

#include "Engine/Core/FileSystem.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <cstdarg>
#include <cstdio>
#include <filesystem>
#include <string>

namespace ember
{
namespace
{
void SetPanelStatusMessage(std::string& statusMessage, const char* format, ...)
{
    char buffer[256]{};
    va_list arguments;
    va_start(arguments, format);
    (void)std::vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    statusMessage.assign(buffer);
}
}

void EditorApplication::DrawDockSpace()
{
    m_dockSpacePanel.Draw(m_resetDockLayoutRequested);
}


void EditorApplication::DrawMenuBar()
{
    EditorMenuBarContext context{
        .isPlaying = m_isPlaying,
        .sceneDirty = m_sceneDirty,
        .scriptSourceDirty = m_scriptSourceDirty,
        .canExport = !m_isPlaying && !m_projectLoadFailed &&
            !m_projectConfiguration.startupScene.empty(),
        .canUndo = m_sceneHistoryController.CanUndo(),
        .canRedo = m_sceneHistoryController.CanRedo(),
        .sceneEmpty = m_scene.IsEmpty(),
        .selectionEmpty = m_entitySelection.Empty(),
        .hasCustomTheme = m_customThemePalette.has_value(),
        .isDarkTheme = m_themeKind == EditorThemeKind::Dark,
        .isLightTheme = m_themeKind == EditorThemeKind::Light,
        .consoleOpen = m_consolePanel.OpenFlag(),
        .showDocumentationCenter = m_showDocumentationCenter,
        .showCodeRelationshipGraph = m_showCodeRelationshipGraph,
        .showScriptSourceEditor = m_showScriptSourceEditor,
        .resetDockLayoutRequested = m_resetDockLayoutRequested,
        .studioBrandName = m_studioBrandName,
        .openProject = [this]()
        {
            const SDL_DialogFileFilter filters[]{{"EMBER Project", "emberproject"}};
            const std::string directory = PathToUtf8(m_projectFilePath.parent_path());
            SDL_ShowOpenFileDialog(&EditorApplication::OpenProjectDialogCallback,
                this, m_window, filters, 1, directory.c_str(), false);
        },
        .prepareNewProject = [this]()
        {
            m_newProjectName = "New Project";
            const auto directory = std::filesystem::current_path() / "New Project";
            m_newProjectDirectory = PathToUtf8(directory);
            m_newProjectTemplate = ProjectTemplateId::Blank2D;
        },
        .saveScene = [this]() { (void)SaveScene(); },
        .loadScene = [this]() { LoadScene(); },
        .prepareExport = [this]()
        {
            const auto projectPath = std::filesystem::absolute(m_projectFilePath).lexically_normal();
            const auto projectRoot = projectPath.parent_path();
            auto outputName = projectRoot.filename().string();
            if (outputName.empty()) outputName = "EMBER-Game";
            const auto output = projectRoot.parent_path() / (outputName + "-Windows");
            m_exportOutputDirectory = PathToUtf8(output);
        },
        .requestExit = [this]() { RequestExit(); },
        .undoScene = [this]() { UndoScene(); },
        .redoScene = [this]() { RedoScene(); },
        .createEntity = [this]() { CreateEntity(); },
        .selectAllEntities = [this]() { SelectAllEntities(); },
        .duplicateSelectedEntity = [this]() { DuplicateSelectedEntity(); },
        .deleteSelectedEntity = [this]() { DeleteSelectedEntity(); },
        .startPlayMode = [this]() { StartPlayMode(); },
        .stopPlayMode = [this]() { StopPlayMode(); },
        .studioBranding = [this]()
        {
            m_studioBrandingName = m_studioBrandName.empty() ? "My Studio" : m_studioBrandName;
            m_studioBrandingTheme = m_themeKind == EditorThemeKind::Light
                ? EditorThemeKind::Light : EditorThemeKind::Dark;
            const EditorColor accent = m_studioAccentColor.value_or(
                EditorColor{0.22F, 0.55F, 0.92F, 1.0F});
            m_studioBrandingAccent[0] = accent.r;
            m_studioBrandingAccent[1] = accent.g;
            m_studioBrandingAccent[2] = accent.b;
            m_studioBrandingAccent[3] = accent.a;
            m_studioBrandingValidation.clear();
            m_openStudioBrandingPopup = true;
        },
        .importTheme = [this]()
        {
            const SDL_DialogFileFilter filters[]{{"EMBER Theme", "embertheme"}};
            const auto directory = PathToUtf8(m_projectFilePath.empty()
                ? std::filesystem::current_path() : m_projectFilePath.parent_path());
            SDL_ShowOpenFileDialog(&EditorApplication::ImportThemeDialogCallback,
                this, m_window, filters, 1, directory.c_str(), false);
        },
        .exportTheme = [this]()
        {
            const SDL_DialogFileFilter filters[]{{"EMBER Theme", "embertheme"}};
            SDL_ShowSaveFileDialog(&EditorApplication::ExportThemeDialogCallback,
                this, m_window, filters, 1, "ember-theme.embertheme");
        },
        .setDarkTheme = [this]()
        {
            m_themeKind = EditorThemeKind::Dark;
            m_customThemePalette.reset();
            m_customThemeName.clear();
            if (!m_preferencesFilePath.empty())
            {
                std::string error;
                if (!EditorThemePreferencesStore::Save(m_preferencesFilePath, m_themeKind, &error))
                    m_logger.Warning("Appearance", "Could not save Editor theme preference: " + error);
            }
        },
        .setLightTheme = [this]()
        {
            m_themeKind = EditorThemeKind::Light;
            m_customThemePalette.reset();
            m_customThemeName.clear();
            if (!m_preferencesFilePath.empty())
            {
                std::string error;
                if (!EditorThemePreferencesStore::Save(m_preferencesFilePath, m_themeKind, &error))
                    m_logger.Warning("Appearance", "Could not save Editor theme preference: " + error);
            }
        },
        .closeScriptEditorWarning = [this]()
        {
            SetPanelStatusMessage(m_statusMessage,
                "Save or discard Script changes before closing the editor");
        },
        .openWorkspaceHelp = [this]() { OpenContextualHelp("editor-workspace"); },
        .openComponentHelp = [this]() { OpenContextualHelp("physics-design"); },
        .refreshAssets = [this]() { RefreshAssets(); }
    };
    EditorMenuBarPanel::Draw(context);
}

void EditorApplication::DrawStudioBrandingModal()
{
    EditorContext context = CreateEditorContext();
    m_studioBrandingPanel.Draw(context, m_openStudioBrandingPopup,
        m_studioBrandingName, m_studioBrandingTheme, m_studioBrandingAccent,
        m_studioBrandingValidation, [this]()
        {
            const SDL_DialogFileFilter filters[]{{"JSON", "json"}};
            SDL_ShowSaveFileDialog(&EditorApplication::ExportStudioBrandingDialogCallback,
                this, m_window, filters, 1, "ember-studio.json");
            ImGui::CloseCurrentPopup();
        });
}


void EditorApplication::DrawInspector()
{
    EditorContext context = CreateEditorContext();
    EditorInspectorPanel::Draw(
        context, m_selectedEntity,
        [this](const std::string& topic) { OpenContextualHelp(topic); },
        [this]() { MarkSceneDirty(); },
        [this](bool changed) { TrackInspectorEdit(changed); });
}


} // namespace ember
