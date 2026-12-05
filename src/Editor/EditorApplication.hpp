#pragma once

#include "Engine/Core/Time.hpp"
#include "Engine/Core/Logger.hpp"
#include "Engine/Audio/AudioEngine.hpp"
#include "Engine/Resources/AssetImportService.hpp"
#include "Engine/Resources/AssetRegistry.hpp"
#include "Engine/Renderer/Camera2D.hpp"
#include "Engine/Scene/Scene.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Platform/InputMap.hpp"
#include "Engine/UI/UIInputRouter2D.hpp"
#include "Engine/Project/ProjectConfiguration.hpp"
#include "Engine/Project/ProjectExporter.hpp"
#include "Engine/Scripting/ScriptRuntime.hpp"
#include "Editor/EditorContext.hpp"
#include "Editor/EditorAssetPreviewController.hpp"
#include "Editor/EditorModes.hpp"
#include "Editor/EditorScriptValidationService.hpp"
#include "Engine/Project/ProjectTemplateService.hpp"
#include "Editor/EditorStatusBar.hpp"
#include "Editor/EditorConsolePanel.hpp"
#include "Editor/EditorExportWindowsPanel.hpp"
#include "Editor/EditorNewProjectPanel.hpp"
#include "Editor/EditorDocumentationPanel.hpp"
#include "Editor/EditorScriptSourcePanel.hpp"
#include "Editor/EditorSceneHierarchyPanel.hpp"
#include "Editor/EditorInputSettingsPanel.hpp"
#include "Editor/EditorProjectSettingsPanel.hpp"
#include "Editor/EditorAssetBrowserPanel.hpp"
#include "Editor/EditorDockSpacePanel.hpp"
#include "Editor/EditorInspectorPanel.hpp"
#include "Editor/EditorStudioBrandingPanel.hpp"
#include "Editor/EditorUnsavedSceneDialogPanel.hpp"
#include "Editor/EditorUnsavedScriptExitDialogPanel.hpp"
#include "Editor/EditorViewportPanel.hpp"
#include "Editor/EditorDialogResultQueue.hpp"
#include "Editor/EditorEventProcessor.hpp"
#include "Editor/EditorPlatformLifecycle.hpp"
#include "Editor/EditorSceneHistoryController.hpp"
#include "Editor/EditorEntityOperationsController.hpp"
#include "Editor/EntitySelection.hpp"
#include "Editor/MultiEdit.hpp"
#include "Editor/EditorTheme.hpp"
#include "Editor/EditorStudioBranding.hpp"
#include "Editor/KnowledgeHub.hpp"
#include "Editor/MarkdownRenderer.hpp"
#include "Editor/CompilationDatabase.hpp"
#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"
#include "Editor/BoundedIncludeTraversalController.hpp"
#include "Editor/EditorQuietIntelligencePanel.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>
#include <SDL3/SDL.h>

struct SDL_Renderer;
struct SDL_Window;

namespace ember
{
class EditorApplication
{
public:
    EditorApplication() = default;
    ~EditorApplication();

    EditorApplication(const EditorApplication&) = delete;
    EditorApplication& operator=(const EditorApplication&) = delete;

    [[nodiscard]] bool Initialize(const std::filesystem::path& projectFile = {});
    void Run();
    void Shutdown();

private:
    void ProcessEvents();
    void ProcessKeyDown(const SDL_KeyboardEvent& key);
    void EnqueueDialogResult(EditorDialogRequestType type, const char* selectedPath);
    void ProcessPendingDialogResults();
    static void SDLCALL OpenProjectDialogCallback(void* userdata, const char* const* filelist, int filter);
    static void SDLCALL ImportThemeDialogCallback(void* userdata, const char* const* filelist, int filter);
    static void SDLCALL ExportThemeDialogCallback(void* userdata, const char* const* filelist, int filter);
    static void SDLCALL ExportStudioBrandingDialogCallback(void* userdata, const char* const* filelist, int filter);
    [[nodiscard]] EditorThemePalette GetActiveThemePalette() const;
    void OpenProjectFromPath(const std::filesystem::path& path);
    void Render();
    void UpdatePlayMode();
    void DrawMenuBar();
    void DrawDockSpace();
    void DrawStudioBrandingModal();
    void DrawInspector();
    void DrawAssetBrowser();
    void DrawProjectSettings();
    void DrawCodeRelationshipGraph();
    void OpenContextualHelp(const std::string& topic);
    void OpenSelectedScriptSource();
    void SaveScriptSource();
    void ReloadScriptSourceFromDisk();
    void ValidateScriptSource();
    void DrawViewport();
    void DrawUnsavedChangesModal();
    void DrawUnsavedScriptExitModal();
    void RequestExit();
    void CreateEntity();
    void DuplicateSelectedEntity();
    void DeleteSelectedEntity();
    void SelectAllEntities();
    void PruneEntitySelection();
    void RequestNewScene(const std::filesystem::path& path);
    void RequestLoadScene(const std::filesystem::path& path);
    void ApplyPendingSceneChange();
    [[nodiscard]] bool LoadSceneFromPath(const std::filesystem::path& path);
    void MarkSceneDirty();
    void TrackInspectorEdit(bool changed);
    void CommitPendingInspectorEdit();
    void CommitViewportTransformHistory();
    void ResetSceneHistory();
    void UndoScene();
    void RedoScene();
    void StartPlayMode();
    void StopPlayMode();
    [[nodiscard]] Scene& GetActiveScene();
    [[nodiscard]] EditorContext CreateEditorContext();
    [[nodiscard]] bool SaveScene();
    void LoadScene();
    void RefreshAssets();
    void LoadSelectedTextureSettings();
    void LoadInputSettings();
    void LoadStartupScene();
    [[nodiscard]] bool SaveInputSettings();
    [[nodiscard]] bool SaveProjectSettings();

    SDL_Window* m_window = nullptr;
    AudioEngine m_audio;
    Logger m_logger{2048};
    Logger m_runtimeLogger{2048};
    EditorAssetPreviewController m_assetPreviewController;
    SDL_Renderer* m_renderer = nullptr;
    bool m_isRunning = false;
    float m_dpiScale = 1.0F;
    float m_fontDpiScale = 1.0F;
    bool m_pendingScriptExit = false;
    Scene m_scene{"Untitled Scene"};
    ComponentRegistry m_componentRegistry;
    Scene m_playScene{"Play Scene"};
    std::unique_ptr<ScriptRuntime> m_scriptRuntime;
    UIInputRouter2D m_uiInputRouter;
    bool m_isPlaying = false;
    EditorThemeKind m_themeKind = EditorThemeKind::Dark;
    std::optional<EditorThemePalette> m_customThemePalette;
    std::string m_customThemeName;
    std::filesystem::path m_preferencesFilePath;
    std::optional<EditorColor> m_studioAccentColor;
    std::string m_studioBrandName;
    bool m_openStudioBrandingPopup = false;
    EditorDialogResultQueue m_dialogResultQueue;
    EditorEventProcessor m_eventProcessor;
    EditorPlatformLifecycle m_platformLifecycle;
    std::string m_studioBrandingName = "My Studio";
    EditorThemeKind m_studioBrandingTheme = EditorThemeKind::Dark;
    float m_studioBrandingAccent[4] = {0.22F, 0.55F, 0.92F, 1.0F};
    std::string m_studioBrandingValidation;
    bool m_hasUserThemePreference = false;
    bool m_sceneDirty = false;
    bool m_inspectorEditPending = false;
    EditorSceneHistoryController m_sceneHistoryController;
    EditorEntityOperationsController m_entityOperationsController;
    PendingSceneChange m_pendingSceneChange = PendingSceneChange::None;
    std::filesystem::path m_pendingScenePath;
    std::filesystem::path m_currentScenePath{"assets/scenes/untitled.emberscene"};
    Time m_time;
    InputMap m_inputMap = InputMap::CreateDefaultMovementMap();
    ProjectConfiguration m_projectConfiguration;
    std::filesystem::path m_projectFilePath{"ember.emberproject"};
    bool m_projectLoadFailed = false;
    std::vector<std::string> m_customInputActions;
    std::string m_rebindAction;
    bool m_replaceActionOnRebind = true;
    std::string m_projectName = "Untitled Project";
    std::string m_clangdPath;
    std::string m_compilationDatabasePath = "build/compile_commands.json";
    std::string m_compilationDatabaseStatus;
    std::unique_ptr<ClangdSession> m_clangdSession;
    std::string m_clangdSessionStatus;
    bool m_showCodeRelationshipGraph = false;
    int m_graphQueryLine = 0;
    int m_graphQueryCharacter = 0;
    int m_graphSelectedSymbol = 0;
    bool m_graphAwaitingCalls = false;
    bool m_graphIncomingPending = false;
    bool m_graphOutgoingPending = false;
    bool m_graphDefinitionPending = false;
    bool m_graphTypeHierarchyPending = false;
    bool m_graphSupertypesPending = false;
    bool m_graphSubtypesPending = false;
    bool m_graphDocumentLinksPending = false;
    BoundedIncludeTraversalController m_includeTraversal;
    bool m_includeTraversalApplied = false;
    bool m_graphRequestHadFailure = false;
    std::string m_graphSelectedNodeId;
    std::string m_graphSelectedDefinitionId;
    std::string m_graphSymbolFilter;
    std::unordered_set<std::string> m_graphCollapsedNodes;
    float m_graphZoom = 1.0F;
    float m_graphPanX = 0.0F;
    float m_graphPanY = 0.0F;
    std::string m_graphStatus;
    nlohmann::json m_graphPreparedItem;
    std::string m_graphTypeHierarchySymbolId;
    nlohmann::json m_graphTypeHierarchySourceItem;
    nlohmann::json m_graphTypeHierarchyPreparedItem;
    CodeGraphDataModel m_codeGraph;
    std::vector<std::string> m_quietIntelligenceDismissedIds;
    std::string m_exportOutputDirectory;
    std::string m_newProjectName = "New Project";
    std::string m_newProjectDirectory;
    ProjectTemplateId m_newProjectTemplate = ProjectTemplateId::Blank2D;
    std::string m_assetDirectory = "assets";
    std::string m_startupScenePath;
    std::string m_newInputActionName;
    std::string m_renamedInputActionName;
    std::string m_selectedCustomInputAction;
    Camera2D m_viewportCamera;
    AssetRegistry m_assetRegistry{"assets"};
    AssetImportService m_assetImportService{"assets"};
    EntityId m_selectedEntity = 0;
    EntitySelection m_entitySelection;
    EntityId m_dragEntityId = 0;
    Vector2 m_dragStartMouseWorld{};
    Vector2 m_dragStartEntityPosition{};
    Vector2 m_dragGizmoAxis{};
    bool m_draggingGizmoAxis = false;
    EditorGizmoMode m_gizmoMode = EditorGizmoMode::Move;
    bool m_gizmoLocalSpace = false;
    int m_dragGizmoAxisIndex = 0;
    bool m_snapTransforms = false;
    bool m_showPhysicsDebugOverlay = false;
    bool m_resetDockLayoutRequested = false;
    EditorConsolePanel m_consolePanel;
    EditorExportWindowsPanel m_exportWindowsPanel;
    EditorNewProjectPanel m_newProjectPanel;
    EditorDocumentationPanel m_documentationPanel;
    EditorScriptSourcePanel m_scriptSourcePanel;
    EditorSceneHierarchyPanel m_sceneHierarchyPanel;
    EditorInputSettingsPanel m_inputSettingsPanel;
    EditorProjectSettingsPanel m_projectSettingsPanel;
    EditorAssetBrowserPanel m_assetBrowserPanel;
    EditorDockSpacePanel m_dockSpacePanel;
    EditorStudioBrandingPanel m_studioBrandingPanel;
    EditorUnsavedSceneDialogPanel m_unsavedSceneDialogPanel;
    EditorUnsavedScriptExitDialogPanel m_unsavedScriptExitDialogPanel;
    EditorViewportPanel m_viewportPanel;
    bool m_showDocumentationCenter = false;
    KnowledgeHub m_knowledgeHub;
    MarkdownRenderer m_markdownRenderer;
    std::array<char, 128> m_documentationSearch{};
    std::size_t m_selectedDocumentationPage = 0;
    std::string m_documentationContent;
    std::string m_documentationError;
    bool m_showScriptSourceEditor = false;
    bool m_scriptSourceDirty = false;
    bool m_allowScriptSourceClose = false;
    std::string m_scriptSourceAssetId;
    std::string m_scriptSourceOriginal;
    EditorScriptValidationState m_scriptValidation;
    std::filesystem::path m_scriptSourcePath;
    std::unique_ptr<std::array<char, 65536>> m_scriptSourceBuffer =
        std::make_unique<std::array<char, 65536>>();
    float m_positionSnap = 16.0F;
    float m_rotationSnapDegrees = 15.0F;
    float m_scaleSnap = 0.1F;
    bool m_draggingRotationGizmo = false;
    bool m_draggingScaleGizmo = false;
    bool m_viewportTransformChanged = false;
    float m_dragStartEntityRotation = 0.0F;
    float m_dragStartMouseAngle = 0.0F;
    Vector2 m_dragStartEntityScale{1.0F, 1.0F};
    std::string m_selectedAssetId;
    std::string m_importSettingsAssetId;
    int m_textureFilter = 0;
    bool m_premultiplyAlpha = false;
    std::string m_scenePath = "assets/scenes/untitled.emberscene";
    std::string m_assetSearch;
    std::string m_scriptImportSource;
    int m_assetTypeFilter = 0;
    std::string m_statusMessage = "Ready";
};
} // namespace ember
