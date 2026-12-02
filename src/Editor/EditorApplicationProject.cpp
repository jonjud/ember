#include "Editor/EditorApplication.hpp"
#include "Editor/EditorProjectSettingsWorkflow.hpp"

#include "Engine/Core/FileSystem.hpp"
#include "Engine/Project/ProjectConfigurationStore.hpp"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace
{
void SetStatusMessage(std::string& statusMessage, const char* format, ...)
{
    // Preserve the previous 255-character display limit while allowing the
    // owning Editor state to use std::string instead of a fixed member buffer.
    char buffer[256]{};
    va_list arguments;
    va_start(arguments, format);
    (void)std::vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    statusMessage.assign(buffer);
}
}

namespace ember
{
void EditorApplication::OpenProjectFromPath(const std::filesystem::path& path)
{
    CommitPendingInspectorEdit();
    if (m_isPlaying || m_sceneDirty || m_scriptSourceDirty)
    {
        SetStatusMessage(m_statusMessage,
            "Save or discard current changes before opening another project");
        return;
    }

    const auto absolutePath = std::filesystem::absolute(path).lexically_normal();
    std::string error;
    const auto configuration = ProjectConfigurationStore::Load(absolutePath, &error);
    if (!configuration)
    {
        SetStatusMessage(m_statusMessage,
            "Open Project failed: %.190s", error.c_str());
        m_logger.Error("Project", error);
        return;
    }

    if (m_clangdSession) m_clangdSession->Stop();
    m_clangdSession.reset();
    m_clangdSessionStatus.clear();
    m_assetPreviewController.StopAudioPreview(m_audio);
    m_assetPreviewController.ClearTextures();
    m_projectFilePath = absolutePath;
    m_projectConfiguration = *configuration;
    m_projectLoadFailed = false;
    m_scene = Scene("Untitled Scene");
    m_scene.SetLogger(&m_logger);
    m_currentScenePath.clear();
    m_selectedEntity = 0;
    m_entitySelection.Clear();
    m_sceneDirty = false;
    m_selectedAssetId.clear();
    m_importSettingsAssetId.clear();
    m_showScriptSourceEditor = false;
    m_scriptSourceDirty = false;
    m_scriptSourceAssetId.clear();
    m_scriptSourcePath.clear();
    m_scriptSourceOriginal.clear();
    m_scriptSourceBuffer->fill('\0');
    m_scriptValidation.Clear();
    LoadInputSettings();
    if (m_projectLoadFailed) return;
    RefreshAssets();
    LoadStartupScene();
    ResetSceneHistory();
    SetStatusMessage(m_statusMessage,
        "Opened project: %.190s", PathToUtf8(absolutePath).c_str());
    m_logger.Info("Project", "Opened project: " + PathToUtf8(absolutePath));
}

void EditorApplication::LoadInputSettings()
{
    const EditorProjectSettingsLoadResult loaded =
        EditorProjectSettingsWorkflow::Load(m_projectFilePath);
    m_projectLoadFailed = !loaded.succeeded;
    if (!loaded.succeeded)
    {
        SetStatusMessage(m_statusMessage,
            "Project settings could not be loaded; saving is disabled: %.160s",
            loaded.error.c_str());
        return;
    }

    m_projectConfiguration = loaded.configuration;
    m_projectName = m_projectConfiguration.name;
    m_assetDirectory = PathToUtf8(m_projectConfiguration.assetDirectory);
    m_startupScenePath = PathToUtf8(m_projectConfiguration.startupScene);
    m_clangdPath = PathToUtf8(m_projectConfiguration.clangdExecutablePath);
    m_compilationDatabasePath = PathToUtf8(m_projectConfiguration.compilationDatabasePath);
    m_inputMap = loaded.inputSettings.inputMap;
    m_customInputActions = loaded.inputSettings.customActions;

    if (loaded.resolvedAssetDirectory)
    {
        m_assetRegistry = AssetRegistry(*loaded.resolvedAssetDirectory);
        m_assetImportService = AssetImportService(*loaded.resolvedAssetDirectory);
    }
    else
    {
        SetStatusMessage(m_statusMessage,
            "Asset directory is invalid; using default asset root");
    }

    if (loaded.projectFileMissing)
        (void)SaveInputSettings();
}

bool EditorApplication::SaveInputSettings()
{
    if (m_projectLoadFailed)
    {
        SetStatusMessage(m_statusMessage,
            "Project save blocked because the existing project file failed to load");
        return false;
    }

    std::string error;
    if (!EditorProjectSettingsWorkflow::SaveInputSettings(
            m_projectFilePath, m_projectConfiguration, m_inputMap,
            m_customInputActions, &error))
    {
        SetStatusMessage(m_statusMessage,
            "Input settings save failed: %.190s", error.c_str());
        return false;
    }
    return true;
}

bool EditorApplication::SaveProjectSettings()
{
    if (m_projectLoadFailed)
    {
        SetStatusMessage(m_statusMessage,
            "Project save blocked; restore or repair the project file first");
        return false;
    }

    const EditorProjectSettingsSaveResult saved =
        EditorProjectSettingsWorkflow::SaveProjectSettings(
            m_projectFilePath, m_projectConfiguration, m_projectName,
            PathFromUtf8(m_assetDirectory), PathFromUtf8(m_startupScenePath),
            PathFromUtf8(m_clangdPath), PathFromUtf8(m_compilationDatabasePath),
            m_inputMap, m_customInputActions);
    if (!saved.succeeded)
    {
        SetStatusMessage(m_statusMessage, "%.255s", saved.error.c_str());
        return false;
    }

    m_projectConfiguration = saved.configuration;
    m_assetRegistry = AssetRegistry(saved.resolvedAssetDirectory);
    m_assetImportService = AssetImportService(saved.resolvedAssetDirectory);
    if (!m_projectConfiguration.startupScene.empty())
    {
        const auto resolvedStartupScene = ProjectConfigurationStore::ResolveStartupScene(
            m_projectFilePath, m_projectConfiguration);
        if (resolvedStartupScene)
            m_scenePath = PathToUtf8(m_projectConfiguration.startupScene);
    }
    RefreshAssets();
    return true;
}
} // namespace ember
