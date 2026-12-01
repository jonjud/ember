#include "Editor/EditorApplication.hpp"
#include "Editor/EditorDockSpacePanel.hpp"
#include "Editor/EditorInspectorPanel.hpp"
#include "Editor/EditorStudioBrandingPanel.hpp"
#include "Editor/EditorUnsavedSceneDialogPanel.hpp"
#include "Editor/EditorTheme.hpp"
#include "Editor/EditorThemePreferences.hpp"
#include "Editor/EditorThemeFile.hpp"
#include "Editor/EditorStudioBranding.hpp"
#include "Editor/KnowledgeHub.hpp"
#include "Editor/ClangdDiscovery.hpp"
#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"
#include "Editor/EditorCodeRelationshipGraphPanel.hpp"

#include "Engine/Scene/SceneSerializer.hpp"
#include "Engine/Core/FileSystem.hpp"
#include "Engine/Physics/PhysicsComponentRegistration.hpp"
#include "Engine/Physics/PhysicsComponents2D.hpp"
#include "Engine/Scene/AnimationComponents2D.hpp"
#include "Engine/Scene/AnimationComponentRegistration.hpp"
#include "Engine/Scene/AudioComponentRegistration.hpp"
#include "Engine/Scripting/ScriptComponentRegistration.hpp"
#include "Engine/Scripting/LuaScriptRuntime.hpp"
#include "Engine/UI/UIComponentRegistration.hpp"
#include "Engine/UI/UILayout2D.hpp"
#include "Engine/Platform/Input.hpp"
#include "Engine/Project/ProjectConfigurationStore.hpp"
#include "Engine/Project/ProjectExporter.hpp"
#include "Engine/Project/ProjectTemplateService.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <vector>
#include <string>
#include <string_view>
#include <filesystem>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace
{
class EditorNoteComponent final : public ember::Component
{
public:
    std::string text = "New note";
    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<EditorNoteComponent>(*this);
    }
};

constexpr int kWindowWidth = 1440;
constexpr int kWindowHeight = 900;

const char* AssetTypeName(ember::AssetType type)
{
    switch (type)
    {
    case ember::AssetType::Texture: return "Texture";
    case ember::AssetType::Audio: return "Audio";
    case ember::AssetType::Scene: return "Scene";
    case ember::AssetType::Script: return "Script";
    }
    return "Unknown";
}

std::optional<std::filesystem::path> ResolveProjectScenePath(
    const std::filesystem::path& projectFilePath,
    const ember::ProjectConfiguration& projectConfiguration,
    const std::filesystem::path& scenePath)
{
    ember::ProjectConfiguration candidate = projectConfiguration;
    candidate.startupScene = scenePath;
    return ember::ProjectConfigurationStore::ResolveStartupScene(
        projectFilePath, candidate);
}

ImVec4 ToImVec4(const ember::EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}

ImU32 ToImU32(const ember::EditorColor& color)
{
    return ImGui::ColorConvertFloat4ToU32(ToImVec4(color));
}

void ApplyEditorTheme(const ember::EditorThemePalette& palette, float dpiScale)
{
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text] = ToImVec4(palette.text);
    colors[ImGuiCol_TextDisabled] = ToImVec4(palette.textDisabled);
    colors[ImGuiCol_WindowBg] = ToImVec4(palette.windowBg);
    colors[ImGuiCol_ChildBg] = ToImVec4(palette.childBg);
    colors[ImGuiCol_PopupBg] = ToImVec4(palette.popupBg);
    colors[ImGuiCol_Border] = ToImVec4(palette.border);
    colors[ImGuiCol_FrameBg] = ToImVec4(palette.frameBg);
    colors[ImGuiCol_FrameBgHovered] = ToImVec4(palette.frameHovered);
    colors[ImGuiCol_FrameBgActive] = ToImVec4(palette.frameActive);
    colors[ImGuiCol_TitleBg] = ToImVec4(palette.titleBg);
    colors[ImGuiCol_TitleBgActive] = ToImVec4(palette.titleActive);
    colors[ImGuiCol_MenuBarBg] = ToImVec4(palette.menuBarBg);
    colors[ImGuiCol_ScrollbarBg] = ToImVec4(palette.scrollbarBg);
    colors[ImGuiCol_ScrollbarGrab] = ToImVec4(palette.scrollbarGrab);
    colors[ImGuiCol_ScrollbarGrabHovered] = ToImVec4(palette.scrollbarGrabHovered);
    colors[ImGuiCol_ScrollbarGrabActive] = ToImVec4(palette.scrollbarGrabActive);
    colors[ImGuiCol_CheckMark] = ToImVec4(palette.checkMark);
    colors[ImGuiCol_SliderGrab] = ToImVec4(palette.sliderGrab);
    colors[ImGuiCol_SliderGrabActive] = ToImVec4(palette.sliderGrabActive);
    colors[ImGuiCol_Button] = ToImVec4(palette.button);
    colors[ImGuiCol_ButtonHovered] = ToImVec4(palette.buttonHovered);
    colors[ImGuiCol_ButtonActive] = ToImVec4(palette.buttonActive);
    colors[ImGuiCol_Header] = ToImVec4(palette.header);
    colors[ImGuiCol_HeaderHovered] = ToImVec4(palette.headerHovered);
    colors[ImGuiCol_HeaderActive] = ToImVec4(palette.headerActive);
    colors[ImGuiCol_Separator] = ToImVec4(palette.separator);
    colors[ImGuiCol_SeparatorHovered] = ToImVec4(palette.accent);
    colors[ImGuiCol_SeparatorActive] = ToImVec4(palette.accent);
    colors[ImGuiCol_ResizeGrip] = ToImVec4(palette.resizeGrip);
    colors[ImGuiCol_ResizeGripHovered] = ToImVec4(palette.accent);
    colors[ImGuiCol_ResizeGripActive] = ToImVec4(palette.accent);
    colors[ImGuiCol_Tab] = ToImVec4(palette.tab);
    colors[ImGuiCol_TabHovered] = ToImVec4(palette.tabHovered);
    colors[ImGuiCol_TabSelected] = ToImVec4(palette.tabActive);
    colors[ImGuiCol_TextSelectedBg] = ToImVec4(palette.selection);
    colors[ImGuiCol_DragDropTarget] = ToImVec4(palette.accent);
    colors[ImGuiCol_NavCursor] = ToImVec4(palette.accent);

    style.WindowRounding = palette.windowRounding * dpiScale;
    style.ChildRounding = palette.childRounding * dpiScale;
    style.FrameRounding = palette.frameRounding * dpiScale;
    style.PopupRounding = palette.popupRounding * dpiScale;
    style.ScrollbarRounding = palette.scrollbarRounding * dpiScale;
    style.GrabRounding = palette.grabRounding * dpiScale;
    style.WindowBorderSize = palette.windowBorderSize * dpiScale;
    style.FrameBorderSize = palette.frameBorderSize * dpiScale;
    style.PopupBorderSize = palette.popupBorderSize * dpiScale;
    style.WindowPadding = ImVec2(palette.windowPaddingX * dpiScale, palette.windowPaddingY * dpiScale);
    style.FramePadding = ImVec2(palette.framePaddingX * dpiScale, palette.framePaddingY * dpiScale);
    style.ItemSpacing = ImVec2(palette.itemSpacingX * dpiScale, palette.itemSpacingY * dpiScale);
    style.ItemInnerSpacing = ImVec2(palette.itemInnerSpacingX * dpiScale, palette.itemInnerSpacingY * dpiScale);
    style.IndentSpacing = palette.indentSpacing * dpiScale;
    style.ScrollbarSize = palette.scrollbarSize * dpiScale;
    style.GrabMinSize = palette.grabMinSize * dpiScale;
}

std::string DocumentationTopicForComponent(std::string_view componentId)
{
    if (componentId.find("joint") != std::string_view::npos) return "joints-design";
    if (componentId.find("collider") != std::string_view::npos) return "multiple-colliders";
    if (componentId.find("physics") != std::string_view::npos) return "physics-design";
    if (componentId.find("audio") != std::string_view::npos) return "audio-design";
    if (componentId.find("script") != std::string_view::npos) return "scripting-design";
    if (componentId.find("ui") != std::string_view::npos || componentId.find("button") != std::string_view::npos) return "ui-verification";
    return "architecture";
}


std::string FindConflictingAction(
    const ember::InputMap& inputMap, SDL_Scancode key, std::string_view ignoredAction)
{
    for (const auto& [action, keys] : inputMap.GetAllBindings())
    {
        if (action == ignoredAction) continue;
        if (std::find(keys.begin(), keys.end(), key) != keys.end()) return action;
    }
    return {};
}

}

namespace ember
{
EditorThemePalette EditorApplication::GetActiveThemePalette() const
{
    EditorThemePalette palette = m_customThemePalette ? *m_customThemePalette
        : GetEditorThemePalette(m_themeKind);
    if (m_studioAccentColor)
    {
        palette.accent = *m_studioAccentColor;
        palette.checkMark = *m_studioAccentColor;
        palette.sliderGrab = *m_studioAccentColor;
        palette.sliderGrabActive = *m_studioAccentColor;
    }
    return palette;
}

EditorApplication::~EditorApplication()
{
    Shutdown();
}

bool EditorApplication::Initialize(const std::filesystem::path& projectFile)
{
    if (!projectFile.empty()) m_projectFilePath = std::filesystem::absolute(projectFile).lexically_normal();
    m_logger.AddSink(std::make_shared<ConsoleLogSink>());

    if (!projectFile.empty())
    {
        std::string error;
        const auto configuration = ProjectConfigurationStore::Load(m_projectFilePath, &error);
        if (!configuration)
        {
            m_logger.Error("Project", "Could not open command-line project: " + error);
            std::cerr << "EMBER Editor: could not open project '"
                      << PathToUtf8(m_projectFilePath) << "': " << error << '\n';
            return false;
        }
    }

    char* preferencePath = SDL_GetPrefPath("EMBER", "EMBER");
    if (preferencePath != nullptr)
    {
        const std::filesystem::path preferenceDirectory =
            std::filesystem::u8path(preferencePath);
        m_preferencesFilePath = preferenceDirectory / "editor-preferences.json";
        SDL_free(preferencePath);

        std::error_code preferenceFileError;
        if (std::filesystem::exists(m_preferencesFilePath, preferenceFileError))
        {
            std::string preferenceError;
            const auto savedTheme = EditorThemePreferencesStore::Load(
                m_preferencesFilePath, &preferenceError);
            if (savedTheme && *savedTheme != EditorThemeKind::Custom)
            {
                m_themeKind = *savedTheme;
                m_hasUserThemePreference = true;
            }
            else if (savedTheme == EditorThemeKind::Custom)
            {
                const auto customTheme = EditorThemeFileStore::Load(
                    preferenceDirectory / "custom-theme.embertheme",
                    &preferenceError);
                if (customTheme)
                {
                    m_themeKind = EditorThemeKind::Custom;
                    m_hasUserThemePreference = true;
                    m_customThemePalette = customTheme->palette;
                    m_customThemeName = customTheme->name;
                    m_logger.Info("Appearance",
                        "Restored custom theme: " + customTheme->name);
                }
                else
                {
                    m_themeKind = EditorThemeKind::Dark;
                    m_logger.Warning("Appearance",
                        "Could not restore custom theme; using Dark theme: " +
                        preferenceError);
                    std::string saveError;
                    if (!EditorThemePreferencesStore::Save(
                            m_preferencesFilePath, m_themeKind, &saveError))
                        m_logger.Warning("Appearance",
                            "Could not reset missing custom theme preference: " +
                            saveError);
                }
            }
            else
            {
                m_themeKind = EditorThemeKind::Dark;
                m_logger.Warning("Appearance",
                    "Could not load Editor theme preference; using Dark theme: " +
                    preferenceError);
            }
        }

        const std::filesystem::path logDirectory = preferenceDirectory / "logs";
        std::error_code logDirectoryError;
        std::filesystem::create_directories(logDirectory, logDirectoryError);
        if (!logDirectoryError)
        {
            auto editorFileSink = std::make_shared<FileLogSink>(
                logDirectory / "ember-editor.log");
            if (editorFileSink->IsOpen())
                m_logger.AddSink(std::move(editorFileSink));
            else
                m_logger.Warning("Logging", "Could not open the Editor log file; console logging remains active");

            auto runtimeFileSink = std::make_shared<FileLogSink>(
                logDirectory / "ember-runtime.log");
            if (runtimeFileSink->IsOpen())
                m_runtimeLogger.AddSink(std::move(runtimeFileSink));
            else
                m_logger.Warning("Logging", "Could not open the game-runtime log file");
        }
        else
        {
            m_logger.Warning("Logging", "Could not create the per-user log directory; console logging remains active");
        }
    }
    else
    {
        m_logger.Warning("Logging", "Could not resolve the per-user log directory; console logging remains active");
    }

    m_logger.Info("Editor", "Initializing EMBER Editor");

    const char* clangdOverride = std::getenv("EMBER_CLANGD_PATH");
    const char* processPath = std::getenv("PATH");
    const auto clangdExecutable = ClangdDiscovery::Find(
        clangdOverride != nullptr ? clangdOverride : "",
        processPath != nullptr ? processPath : "");
    if (clangdExecutable)
        m_logger.Info("Code Intelligence",
            "Found optional clangd executable: " + clangdExecutable->string());
    else
        m_logger.Info("Code Intelligence",
            "clangd is not installed or not configured; Code Relationship Graph semantic indexing is unavailable");
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        m_logger.Error("Platform", std::string("SDL initialization failed: ") + SDL_GetError());
        std::cerr << "EMBER Editor: SDL initialization failed: " << SDL_GetError() << '\n';
        return false;
    }

    const char* executableDirectory = SDL_GetBasePath();
    if (executableDirectory != nullptr)
    {
        std::vector<std::filesystem::path> documentationRoots;
        if (const char* overridePath = std::getenv("EMBER_DOCUMENTATION_PATH");
            overridePath != nullptr && overridePath[0] != 0)
            documentationRoots.push_back(std::filesystem::u8path(overridePath));
        documentationRoots.push_back(
            std::filesystem::u8path(executableDirectory) / "documentation");
        documentationRoots.push_back(std::filesystem::current_path() / "docs");

        if (!m_knowledgeHub.LoadFromCandidates(
            documentationRoots, EMBER_ENGINE_VERSION))
        {
            m_documentationError = m_knowledgeHub.GetError();
            m_logger.Warning("Documentation", m_documentationError);
        }
        else
        {
            if (!m_knowledgeHub.GetVersionWarning().empty())
                m_logger.Warning("Documentation", m_knowledgeHub.GetVersionWarning());
            m_logger.Info("Documentation", "Loaded documentation from " +
                m_knowledgeHub.GetRoot().string() + " for EMBER " +
                m_knowledgeHub.GetEngineVersion());
        }

        const std::filesystem::path brandingPath =
            std::filesystem::u8path(executableDirectory) / "ember-studio.json";
        std::error_code brandingFileError;
        if (std::filesystem::exists(brandingPath, brandingFileError))
        {
            std::string brandingError;
            const auto branding = EditorStudioBrandingStore::Load(
                brandingPath, &brandingError);
            if (branding)
            {
                m_studioBrandName = branding->brandName;
                m_studioAccentColor = branding->accentColor;
                if (!m_hasUserThemePreference)
                    m_themeKind = branding->defaultTheme;
                m_logger.Info("Appearance",
                    "Loaded studio branding: " + branding->brandName);
            }
            else
            {
                m_logger.Warning("Appearance",
                    "Ignored invalid studio branding: " + brandingError);
            }
        }
    }

    if (!m_audio.Initialize())
    {
        m_logger.Warning("Audio", "Audio device unavailable; continuing without audio");
        std::cerr << "EMBER Editor: Audio device unavailable; continuing without audio.\n";
    }

    const std::string windowTitle = m_studioBrandName.empty()
        ? "EMBER Editor" : "EMBER Editor - " + m_studioBrandName;
    m_window = SDL_CreateWindow(windowTitle.c_str(), kWindowWidth, kWindowHeight, SDL_WINDOW_RESIZABLE);
    if (m_window == nullptr)
    {
        m_logger.Error("Platform", std::string("Window creation failed: ") + SDL_GetError());
        std::cerr << "EMBER Editor: Window creation failed: " << SDL_GetError() << '\n';
        Shutdown();
        return false;
    }

    m_renderer = SDL_CreateRenderer(m_window, nullptr);
    if (m_renderer == nullptr)
    {
        m_logger.Error("Renderer", std::string("Renderer creation failed: ") + SDL_GetError());
        std::cerr << "EMBER Editor: Renderer creation failed: " << SDL_GetError() << '\n';
        Shutdown();
        return false;
    }

    (void)SDL_SetRenderVSync(m_renderer, 1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& imguiIO = ImGui::GetIO();
    imguiIO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
    const float dpiScale = std::max(SDL_GetWindowDisplayScale(m_window), 1.0F);
    const char* fontBasePath = SDL_GetBasePath();
    if (fontBasePath != nullptr)
    {
        const std::filesystem::path thaiFontPath =
            std::filesystem::u8path(fontBasePath) / "fonts" / "NotoSansThai-VF.ttf";
        const std::string thaiFontPathUtf8 = PathToUtf8(thaiFontPath);
        ImFont* thaiFont = imguiIO.Fonts->AddFontFromFileTTF(
            thaiFontPathUtf8.c_str(), 16.0F * dpiScale, nullptr,
            imguiIO.Fonts->GetGlyphRangesThai());
        if (thaiFont != nullptr) imguiIO.FontDefault = thaiFont;
        else m_logger.Warning("Editor", "Could not load bundled Noto Sans Thai font; using ImGui default font");
    }
    else
    {
        m_logger.Warning("Editor", "Could not resolve Editor executable path for bundled fonts");
    }
    m_dpiScale = dpiScale;
    m_fontDpiScale = dpiScale;
    imguiIO.FontGlobalScale = 1.0F;
    ApplyEditorTheme(GetActiveThemePalette(), m_dpiScale);

    if (!ImGui_ImplSDL3_InitForSDLRenderer(m_window, m_renderer))
    {
        std::cerr << "EMBER Editor: ImGui SDL3 platform initialization failed.\n";
        Shutdown();
        return false;
    }
    if (!ImGui_ImplSDLRenderer3_Init(m_renderer))
    {
        std::cerr << "EMBER Editor: ImGui SDL renderer initialization failed.\n";
        Shutdown();
        return false;
    }

    m_componentRegistry.Register<EditorNoteComponent>("ember.note", "Note",
        [](const ember::Component& component) -> nlohmann::json
        {
            return nlohmann::json{{"text", static_cast<const EditorNoteComponent&>(component).text}};
        },
        [](ember::Component& component, const nlohmann::json& data)
        {
            if (!data.is_object() || !data.contains("text") || !data.at("text").is_string()) return false;
            const std::string text = data.at("text").get<std::string>();
            if (text.size() > 4096) return false;
            static_cast<EditorNoteComponent&>(component).text = text;
            return true;
        });
    (void)m_componentRegistry.RegisterProperty<EditorNoteComponent>(
        "ember.note", "text", "Text", &EditorNoteComponent::text);

    if (!RegisterPhysicsComponents(m_componentRegistry))
    {
        std::cerr << "EMBER Editor: Physics component registration failed.\n";
        return false;
    }

    if (!RegisterAnimationComponents(m_componentRegistry))
    {
        std::cerr << "EMBER Editor: Animation component registration failed.\n";
        return false;
    }

    if (!RegisterAudioComponents(m_componentRegistry))
    {
        std::cerr << "EMBER Editor: Audio component registration failed.\n";
        return false;
    }

    if (!RegisterScriptComponent(m_componentRegistry))
    {
        std::cerr << "EMBER Editor: Script component registration failed.\n";
        return false;
    }

    if (!RegisterUIComponents(m_componentRegistry))
    {
        std::cerr << "EMBER Editor: UI component registration failed.\n";
        return false;
    }

    LoadInputSettings();
    RefreshAssets();
    LoadStartupScene();
    ResetSceneHistory();
    m_isRunning = true;
    m_logger.Info("Editor", "EMBER Editor initialized successfully");
    return true;
}

void EditorApplication::Run()
{
    m_time.Reset();
    while (m_isRunning)
    {
        ProcessEvents();
        ProcessPendingDialogResults();
        m_time.Tick();
        UpdatePlayMode();
        Render();
    }
}

void EditorApplication::UpdatePlayMode()
{
    if (!m_isPlaying)
    {
        return;
    }

    m_inputMap.Update();
    m_playScene.Update(std::clamp(m_time.DeltaSeconds(), 0.0F, 0.05F),
        m_inputMap.GetActionState());

    Entity* entity = m_playScene.FindEntity(m_selectedEntity);
    if (entity == nullptr || !entity->IsActive())
    {
        return;
    }

    const MovementComponent2D& movement = entity->GetMovementComponent();
    if (!movement.enabled || movement.speed <= 0.0F)
    {
        return;
    }

    Vector2 direction{};
    if (m_inputMap.IsActionDown("MoveLeft")) direction.x -= 1.0F;
    if (m_inputMap.IsActionDown("MoveRight")) direction.x += 1.0F;
    if (m_inputMap.IsActionDown("MoveUp")) direction.y -= 1.0F;
    if (m_inputMap.IsActionDown("MoveDown")) direction.y += 1.0F;

    const float lengthSquared = direction.x * direction.x + direction.y * direction.y;
    if (lengthSquared <= 0.0F)
    {
        return;
    }

    const float inverseLength = 1.0F / std::sqrt(lengthSquared);
    const float deltaSeconds = std::clamp(m_time.DeltaSeconds(), 0.0F, 0.05F);
    auto& position = entity->GetTransform().position;
    position.x += direction.x * inverseLength * movement.speed * deltaSeconds;
    position.y += direction.y * inverseLength * movement.speed * deltaSeconds;
}

void EditorApplication::Shutdown()
{
    if (m_clangdSession) m_clangdSession->Stop();
    m_clangdSession.reset();
    if (m_isPlaying) StopPlayMode();
    if (m_isPlaying)
    {
        m_playScene.Stop();
        m_playScene.Clear();
        m_isPlaying = false;
    }
    StopAudioPreview();
    m_audio.Shutdown();
    m_markdownRenderer.ClearTextures();
    ClearPreviewTextures();
    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }
    if (m_renderer != nullptr)
    {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
    if (m_window != nullptr)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }
    SDL_Quit();
    m_isRunning = false;
}

void EditorApplication::EnqueueDialogResult(
    DialogRequestType type, const char* selectedPath)
{
    PendingDialogResult result;
    result.type = type;
    result.cancelled = selectedPath == nullptr || selectedPath[0] == '\\0';
    if (!result.cancelled) result.pathUtf8 = selectedPath;

    std::lock_guard lock(m_dialogResultMutex);
    m_dialogResults.push_back(std::move(result));
}

void EditorApplication::ProcessPendingDialogResults()
{
    std::deque<PendingDialogResult> pending;
    {
        std::lock_guard lock(m_dialogResultMutex);
        pending.swap(m_dialogResults);
    }

    for (const PendingDialogResult& result : pending)
    {
        if (result.cancelled)
        {
            const char* message = "File dialog cancelled";
            switch (result.type)
            {
            case DialogRequestType::OpenProject: message = "Open Project cancelled"; break;
            case DialogRequestType::ImportTheme: message = "Import Theme cancelled"; break;
            case DialogRequestType::ExportTheme: message = "Export Theme cancelled"; break;
            case DialogRequestType::ExportStudioBranding: message = "Studio branding export cancelled"; break;
            }
            std::snprintf(m_statusMessage, sizeof(m_statusMessage), "%s", message);
            continue;
        }

        const std::filesystem::path selectedPath = PathFromUtf8(result.pathUtf8);
        if (result.type == DialogRequestType::OpenProject)
        {
            OpenProjectFromPath(selectedPath);
        }
        else if (result.type == DialogRequestType::ImportTheme)
        {
            std::string error;
            const auto theme = EditorThemeFileStore::Load(selectedPath, &error);
            if (!theme)
            {
                std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                    "Import Theme failed: %.180s", error.c_str());
                m_logger.Warning("Appearance", "Could not import theme: " + error);
                continue;
            }

            m_themeKind = EditorThemeKind::Custom;
            m_customThemePalette = theme->palette;
            m_customThemeName = theme->name;
            if (!m_preferencesFilePath.empty())
            {
                const auto storedThemePath =
                    m_preferencesFilePath.parent_path() / "custom-theme.embertheme";
                std::string saveError;
                if (EditorThemeFileStore::Save(storedThemePath, theme->name,
                        theme->palette, &saveError))
                {
                    if (!EditorThemePreferencesStore::Save(
                            m_preferencesFilePath, EditorThemeKind::Custom, &saveError))
                        m_logger.Warning("Appearance",
                            "Custom theme is active for this session but its preference could not be saved: " +
                            saveError);
                }
                else
                {
                    m_logger.Warning("Appearance",
                        "Custom theme is active for this session but could not be stored: " +
                        saveError);
                }
            }
            else
            {
                m_logger.Warning("Appearance",
                    "Custom theme is active for this session only because the preferences directory is unavailable");
            }
            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                "Imported theme: %.200s", theme->name.c_str());
            m_logger.Info("Appearance", "Imported theme: " + theme->name);
        }
        else if (result.type == DialogRequestType::ExportTheme)
        {
            std::filesystem::path path = selectedPath;
            if (path.extension() != ".embertheme") path += ".embertheme";
            const std::string name = m_customThemeName.empty()
                ? "EMBER Theme" : m_customThemeName;
            std::string error;
            if (!EditorThemeFileStore::Save(path, name, GetActiveThemePalette(), &error))
            {
                std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                    "Export Theme failed: %.180s", error.c_str());
                m_logger.Warning("Appearance", "Could not export theme: " + error);
                continue;
            }
            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                "Exported theme: %.200s", PathToUtf8(path).c_str());
            m_logger.Info("Appearance", "Exported theme: " + PathToUtf8(path));
        }
        else if (result.type == DialogRequestType::ExportStudioBranding)
        {
            std::filesystem::path path = selectedPath;
            if (path.extension() != ".json") path += ".json";
            EditorStudioBranding branding;
            branding.brandName = m_studioBrandingName;
            branding.defaultTheme = m_studioBrandingTheme == 1
                ? EditorThemeKind::Light : EditorThemeKind::Dark;
            branding.accentColor = {m_studioBrandingAccent[0], m_studioBrandingAccent[1],
                m_studioBrandingAccent[2], m_studioBrandingAccent[3]};
            std::string error;
            if (!EditorStudioBrandingStore::Save(path, branding, &error))
            {
                std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                    "Studio branding save failed: %.180s", error.c_str());
                m_logger.Warning("Appearance", "Could not save studio branding: " + error);
                continue;
            }
            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                "Saved studio branding: %.190s", PathToUtf8(path).c_str());
            m_logger.Info("Appearance", "Saved studio branding: " + PathToUtf8(path));
        }
    }
}

void SDLCALL EditorApplication::ImportThemeDialogCallback(
    void* userdata, const char* const* filelist, int filter)
{
    (void)filter;
    auto* application = static_cast<EditorApplication*>(userdata);
    if (application == nullptr) return;
    application->EnqueueDialogResult(DialogRequestType::ImportTheme,
        filelist != nullptr ? filelist[0] : nullptr);
}

void SDLCALL EditorApplication::ExportThemeDialogCallback(
    void* userdata, const char* const* filelist, int filter)
{
    (void)filter;
    auto* application = static_cast<EditorApplication*>(userdata);
    if (application == nullptr) return;
    application->EnqueueDialogResult(DialogRequestType::ExportTheme,
        filelist != nullptr ? filelist[0] : nullptr);
}

void SDLCALL EditorApplication::ExportStudioBrandingDialogCallback(
    void* userdata, const char* const* filelist, int filter)
{
    (void)filter;
    auto* application = static_cast<EditorApplication*>(userdata);
    if (application == nullptr) return;
    application->EnqueueDialogResult(DialogRequestType::ExportStudioBranding,
        filelist != nullptr ? filelist[0] : nullptr);
}

void SDLCALL EditorApplication::OpenProjectDialogCallback(
    void* userdata, const char* const* filelist, int filter)
{
    (void)filter;
    auto* application = static_cast<EditorApplication*>(userdata);
    if (application == nullptr) return;
    application->EnqueueDialogResult(DialogRequestType::OpenProject,
        filelist != nullptr ? filelist[0] : nullptr);
}

void EditorApplication::OpenProjectFromPath(const std::filesystem::path& path)
{
    CommitPendingInspectorEdit();
    if (m_isPlaying || m_sceneDirty || m_scriptSourceDirty)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Save or discard current changes before opening another project");
        return;
    }

    const auto absolutePath = std::filesystem::absolute(path).lexically_normal();
    std::string error;
    const auto configuration = ProjectConfigurationStore::Load(absolutePath, &error);
    if (!configuration)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Open Project failed: %.190s", error.c_str());
        m_logger.Error("Project", error);
        return;
    }

    if (m_clangdSession) m_clangdSession->Stop();
    m_clangdSession.reset();
    m_clangdSessionStatus.clear();
    StopAudioPreview();
    ClearPreviewTextures();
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
    m_scriptSourceBuffer.fill('\0');
    m_hasScriptValidationResult = false;
    m_scriptValidationMessage.clear();
    m_scriptValidationLine = 0;
    m_scriptValidationColumn = 0;
    LoadInputSettings();
    if (m_projectLoadFailed) return;
    RefreshAssets();
    LoadStartupScene();
    ResetSceneHistory();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Opened project: %.190s", PathToUtf8(absolutePath).c_str());
    m_logger.Info("Project", "Opened project: " + PathToUtf8(absolutePath));
}

void EditorApplication::ProcessEvents()
{
    SDL_Event event{};
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);
        if (event.type == SDL_EVENT_QUIT ||
            (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
             event.window.windowID == SDL_GetWindowID(m_window)))
        {
            RequestExit();
        }
        else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            if (!m_rebindAction.empty())
            {
                if (event.key.scancode == SDL_SCANCODE_ESCAPE)
                {
                    m_rebindAction.clear();
                    std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Key binding cancelled");
                }
                else if (event.key.scancode != SDL_SCANCODE_UNKNOWN)
                {
                    const std::string action = m_rebindAction;
                    InputMap candidate = m_inputMap;
                    if (m_replaceActionOnRebind)
                    {
                        candidate.ClearAction(action);
                    }
                    const std::string conflict =
                        FindConflictingAction(candidate, event.key.scancode, action);
                    const char* keyName = SDL_GetScancodeName(event.key.scancode);
                    bool added = false;
                    if (!conflict.empty())
                    {
                        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                            "Key already belongs to %.150s", conflict.c_str());
                    }
                    else
                    {
                        added = candidate.BindAction(action, event.key.scancode);
                        if (added)
                        {
                            m_inputMap = std::move(candidate);
                            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                                "Bound %.100s to %.100s", action.c_str(),
                                keyName != nullptr && keyName[0] != '\0' ? keyName : "Unknown");
                        }
                        else
                        {
                            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                                "That key is already bound to this action");
                        }
                    }
                    m_rebindAction.clear();
                    if (added && !SaveInputSettings())
                    {
                        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                            "Binding changed but project settings could not be saved");
                    }
                }
                continue;
            }

            const ImGuiIO& io = ImGui::GetIO();
            if (!io.WantCaptureKeyboard && !io.WantTextInput)
            {
                if (event.key.key == SDLK_F1)
                {
                    m_showDocumentationCenter = true;
                }
                else if (!m_isPlaying && (event.key.mod & SDL_KMOD_CTRL) != 0 &&
                    event.key.key == SDLK_A)
                {
                    SelectAllEntities();
                }
                else if (!m_isPlaying && (event.key.mod & SDL_KMOD_CTRL) != 0 &&
                    event.key.key == SDLK_Z && (event.key.mod & SDL_KMOD_SHIFT) != 0)
                {
                    RedoScene();
                }
                else if (!m_isPlaying && (event.key.mod & SDL_KMOD_CTRL) != 0 &&
                    event.key.key == SDLK_Z)
                {
                    UndoScene();
                }
                else if (!m_isPlaying && (event.key.mod & SDL_KMOD_CTRL) != 0 &&
                    event.key.key == SDLK_Y)
                {
                    RedoScene();
                }
                else if (!m_isPlaying && event.key.key == SDLK_S &&
                    (event.key.mod & SDL_KMOD_CTRL) != 0)
                {
                    (void)SaveScene();
                }
                else if (event.key.key == SDLK_F5 && (event.key.mod & SDL_KMOD_SHIFT) != 0)
                {
                    StopPlayMode();
                }
                else if (event.key.key == SDLK_F5)
                {
                    StartPlayMode();
                }
                else if (!m_isPlaying && event.key.key == SDLK_D &&
                    (event.key.mod & SDL_KMOD_CTRL) != 0)
                {
                    DuplicateSelectedEntity();
                }
                else if (!m_isPlaying && event.key.key == SDLK_DELETE)
                {
                    DeleteSelectedEntity();
                }
            }
        }
    }
}

void EditorApplication::Render()
{
    if (m_clangdSession && m_clangdSession->GetState() != ClangdSession::State::Stopped &&
        m_clangdSession->GetState() != ClangdSession::State::Failed)
    {
        if (!m_clangdSession->Pump())
        {
            m_clangdSessionStatus = "clangd failed: " + m_clangdSession->GetError();
            m_logger.Warning("Code Intelligence", m_clangdSessionStatus);
        }
        else if (m_clangdSession->GetState() == ClangdSession::State::Ready)
        {
            if (m_clangdSession->HasDiagnostics())
                m_clangdSessionStatus = "clangd ready; " + std::to_string(m_clangdSession->GetDiagnostics().size()) + " diagnostics reported for the first translation unit.";
            else
                m_clangdSessionStatus = "clangd ready; waiting for diagnostics (indexing may still be in progress).";
        }
    }
    const float currentDpiScale = std::max(SDL_GetWindowDisplayScale(m_window), 1.0F);
    if (std::abs(currentDpiScale - m_dpiScale) > 0.01F)
    {
        m_dpiScale = currentDpiScale;
        ImGui::GetIO().FontGlobalScale = m_dpiScale / m_fontDpiScale;
    }
    ApplyEditorTheme(GetActiveThemePalette(), m_dpiScale);
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();

    DrawMenuBar();
    DrawDockSpace();
    EditorContext editorContext = CreateEditorContext();
    m_newProjectPanel.Draw(editorContext, m_newProjectName, m_newProjectDirectory,
        m_newProjectTemplate, m_sceneDirty, m_scriptSourceDirty,
        [this](const ProjectTemplateResult& result)
        {
            m_projectFilePath = result.projectFile;
            m_projectLoadFailed = false;
            m_sceneDirty = false;
            m_selectedEntity = 0;
            m_entitySelection.Clear();
            m_scriptSourceDirty = false;
            m_showScriptSourceEditor = false;
            m_scriptSourceAssetId.clear();
            m_scriptSourcePath.clear();
            m_scriptSourceOriginal.clear();
            m_scriptValidationMessage.clear();
            LoadInputSettings();
            LoadStartupScene();
            RefreshAssets();
        });
    DrawStudioBrandingModal();
    m_sceneHierarchyPanel.Draw(editorContext, m_selectedEntity, m_sceneDirty,
        [this]() { CreateEntity(); },
        [this]() { MarkSceneDirty(); },
        [this]() { DuplicateSelectedEntity(); },
        [this]() { DeleteSelectedEntity(); });
    DrawInspector();
    DrawAssetBrowser();
    m_inputSettingsPanel.Draw(editorContext, m_inputMap, m_customInputActions,
        m_rebindAction, m_replaceActionOnRebind, m_newInputActionName,
        m_renamedInputActionName, m_selectedCustomInputAction,
        [this]() { return SaveInputSettings(); });
    DrawProjectSettings();
    DrawCodeRelationshipGraph();
    m_exportWindowsPanel.Draw(editorContext, m_projectFilePath, m_exportOutputDirectory,
        m_sceneDirty, m_projectLoadFailed);
    m_consolePanel.Draw(editorContext);
    m_documentationPanel.Draw(editorContext, m_showDocumentationCenter,
        m_knowledgeHub, m_markdownRenderer, m_documentationSearch,
        m_selectedDocumentationPage, m_documentationContent,
        m_documentationError, m_renderer);
    m_scriptSourcePanel.Draw(editorContext,
        m_showScriptSourceEditor,
        m_scriptSourceDirty,
        m_allowScriptSourceClose,
        m_scriptSourceAssetId,
        m_scriptSourceOriginal,
        m_scriptSourcePath,
        m_scriptSourceBuffer,
        m_hasScriptValidationResult,
        m_scriptValidationSucceeded,
        m_scriptValidationMessage,
        m_scriptValidationLine,
        m_scriptValidationColumn,
        [this]() { SaveScriptSource(); },
        [this]() { ValidateScriptSource(); },
        [this]() { ReloadScriptSourceFromDisk(); });
    DrawViewport();
    DrawUnsavedChangesModal();
    DrawUnsavedScriptExitModal();

    DrawEditorStatusBar(editorContext);

    ImGui::Render();
    const EditorColor canvas = GetActiveThemePalette().canvasBackground;
    SDL_SetRenderDrawColor(m_renderer,
        static_cast<Uint8>(canvas.r * 255.0F),
        static_cast<Uint8>(canvas.g * 255.0F),
        static_cast<Uint8>(canvas.b * 255.0F), 255);
    SDL_RenderClear(m_renderer);
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), m_renderer);
    SDL_RenderPresent(m_renderer);
}

void EditorApplication::DrawDockSpace()
{
    m_dockSpacePanel.Draw(m_resetDockLayoutRequested);
}


void EditorApplication::DrawMenuBar()
{
    bool openNewProjectPopup = false;
    bool openExportPopup = false;
    if (!ImGui::BeginMainMenuBar())
    {
        return;
    }

    if (ImGui::BeginMenu("File"))
    {
        const bool canOpenProject = !m_isPlaying && !m_sceneDirty && !m_scriptSourceDirty;
        if (ImGui::MenuItem("Open Project...", nullptr, false, canOpenProject))
        {
            const SDL_DialogFileFilter filters[]{{"EMBER Project", "emberproject"}};
            const std::string directory = PathToUtf8(m_projectFilePath.parent_path());
            SDL_ShowOpenFileDialog(&EditorApplication::OpenProjectDialogCallback,
                this, m_window, filters, 1, directory.c_str(), false);
        }
        ImGui::Separator();
        const bool canCreateProject = !m_isPlaying && !m_sceneDirty && !m_scriptSourceDirty;
        if (ImGui::MenuItem("New Project...", nullptr, false, canCreateProject))
        {
            std::snprintf(m_newProjectName, sizeof(m_newProjectName), "%s", "New Project");
            const auto defaultDirectory = std::filesystem::current_path() / "New Project";
            std::snprintf(m_newProjectDirectory, sizeof(m_newProjectDirectory), "%s",
                PathToUtf8(defaultDirectory).c_str());
            m_newProjectTemplate = 0;
            openNewProjectPopup = true;
        }
        ImGui::Separator();
        ImGui::BeginDisabled(m_isPlaying);
        if (ImGui::MenuItem("Save Scene", "Ctrl+S")) (void)SaveScene();
        if (ImGui::MenuItem("Load Scene")) LoadScene();
        ImGui::EndDisabled();
        ImGui::Separator();
        const bool canExport = !m_isPlaying && !m_projectLoadFailed &&
            !m_projectConfiguration.startupScene.empty();
        if (ImGui::MenuItem("Export Windows Game...", nullptr, false, canExport))
        {
            const auto projectPath = std::filesystem::absolute(m_projectFilePath).lexically_normal();
            const auto projectRoot = projectPath.parent_path();
            auto outputName = projectRoot.filename().string();
            if (outputName.empty()) outputName = "EMBER-Game";
            const auto defaultOutput = projectRoot.parent_path() / (outputName + "-Windows");
            std::snprintf(m_exportOutputDirectory, sizeof(m_exportOutputDirectory), "%s",
                PathToUtf8(defaultOutput).c_str());
            openExportPopup = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit")) RequestExit();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edit"))
    {
        ImGui::BeginDisabled(m_isPlaying || !m_sceneUndoHistory.CanUndo());
        if (ImGui::MenuItem("Undo", "Ctrl+Z")) UndoScene();
        ImGui::EndDisabled();
        ImGui::BeginDisabled(m_isPlaying || !m_sceneUndoHistory.CanRedo());
        if (ImGui::MenuItem("Redo", "Ctrl+Y")) RedoScene();
        ImGui::EndDisabled();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Entity"))
    {
        if (ImGui::MenuItem("Create Empty Entity")) CreateEntity();
        ImGui::Separator();
        ImGui::BeginDisabled(m_isPlaying || m_scene.IsEmpty());
        if (ImGui::MenuItem("Select All", "Ctrl+A")) SelectAllEntities();
        ImGui::EndDisabled();
        ImGui::BeginDisabled(m_isPlaying || m_entitySelection.Empty());
        if (ImGui::MenuItem("Duplicate Selected", "Ctrl+D")) DuplicateSelectedEntity();
        if (ImGui::MenuItem("Delete Selected", "Delete")) DeleteSelectedEntity();
        ImGui::EndDisabled();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Scene"))
    {
        if (!m_isPlaying && ImGui::MenuItem("Play", "F5")) StartPlayMode();
        if (m_isPlaying && ImGui::MenuItem("Stop", "Shift+F5")) StopPlayMode();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Appearance"))
    {
        const SDL_DialogFileFilter themeFilters[]{{"EMBER Theme", "embertheme"}};
        const std::string themeDirectory = PathToUtf8(
            m_projectFilePath.empty() ? std::filesystem::current_path()
                                      : m_projectFilePath.parent_path());
        if (!m_studioBrandName.empty())
            ImGui::TextDisabled("Studio: %s", m_studioBrandName.c_str());
        if (ImGui::MenuItem("Studio Branding..."))
        {
            std::snprintf(m_studioBrandingName, sizeof(m_studioBrandingName), "%s",
                m_studioBrandName.empty() ? "My Studio" : m_studioBrandName.c_str());
            m_studioBrandingTheme = m_themeKind == EditorThemeKind::Light ? 1 : 0;
            const EditorColor accent = m_studioAccentColor.value_or(EditorColor{0.22F, 0.55F, 0.92F, 1.0F});
            m_studioBrandingAccent[0] = accent.r; m_studioBrandingAccent[1] = accent.g;
            m_studioBrandingAccent[2] = accent.b; m_studioBrandingAccent[3] = accent.a;
            m_studioBrandingValidation.clear();
            m_openStudioBrandingPopup = true;
        }
        if (ImGui::MenuItem("Import Theme..."))
        {
            SDL_ShowOpenFileDialog(&EditorApplication::ImportThemeDialogCallback,
                this, m_window, themeFilters, 1, themeDirectory.c_str(), false);
        }
        if (ImGui::MenuItem("Export Theme..."))
        {
            SDL_ShowSaveFileDialog(&EditorApplication::ExportThemeDialogCallback,
                this, m_window, themeFilters, 1, "ember-theme.embertheme");
        }
        ImGui::Separator();
        if (m_customThemePalette)
            ImGui::MenuItem("Custom", nullptr, true, false);
        const auto saveThemePreference = [this]()
        {
            if (m_preferencesFilePath.empty()) return;
            std::string error;
            if (!EditorThemePreferencesStore::Save(
                    m_preferencesFilePath, m_themeKind, &error))
                m_logger.Warning("Appearance",
                    "Could not save Editor theme preference: " + error);
        };
        if (ImGui::MenuItem("Dark", nullptr, m_themeKind == EditorThemeKind::Dark))
        {
            m_themeKind = EditorThemeKind::Dark;
            m_customThemePalette.reset();
            m_customThemeName.clear();
            saveThemePreference();
        }
        if (ImGui::MenuItem("Light", nullptr, m_themeKind == EditorThemeKind::Light))
        {
            m_themeKind = EditorThemeKind::Light;
            m_customThemePalette.reset();
            m_customThemeName.clear();
            saveThemePreference();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Window"))
    {
        if (ImGui::MenuItem("Reset Layout"))
            m_resetDockLayoutRequested = true;
        ImGui::Separator();
        ImGui::MenuItem("Console", nullptr, &m_consolePanel.OpenFlag());
        ImGui::MenuItem("Documentation Center", "F1", &m_showDocumentationCenter);
        ImGui::MenuItem("Code Relationship Graph", nullptr, &m_showCodeRelationshipGraph);
        if (ImGui::MenuItem("Script Source Editor", nullptr, m_showScriptSourceEditor))
        {
            if (m_showScriptSourceEditor && m_scriptSourceDirty)
            {
                std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                    "Save or discard Script changes before closing the editor");
            }
            else
            {
                m_showScriptSourceEditor = !m_showScriptSourceEditor;
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help"))
    {
        if (ImGui::MenuItem("Documentation Center", "F1"))
            m_showDocumentationCenter = true;
        if (ImGui::MenuItem("Editor Workspace Help")) OpenContextualHelp("editor-workspace");
        if (ImGui::MenuItem("Component Help")) OpenContextualHelp("physics-design");
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Assets"))
    {
        if (ImGui::MenuItem("Refresh Asset Browser")) RefreshAssets();
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();

    // Open modal popups at the root ID scope used by BeginPopupModal.
    if (openNewProjectPopup) ImGui::OpenPopup("Create New Project");
    if (openExportPopup) ImGui::OpenPopup("Export Windows Game");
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

// Input Settings UI is implemented by EditorInputSettingsPanel.

void EditorApplication::DrawCodeRelationshipGraph()
{
    EditorCodeRelationshipGraphPanel::Draw(
        m_showCodeRelationshipGraph, m_clangdSession.get(),
        m_graphQueryLine, m_graphQueryCharacter, m_graphSelectedSymbol,
        m_graphAwaitingCalls, m_graphIncomingPending, m_graphOutgoingPending,
        m_graphRequestHadFailure, m_graphSelectedNodeId, m_graphSymbolFilter,
        m_graphCollapsedNodes, m_graphZoom, m_graphPanX, m_graphPanY,
        m_graphStatus, m_graphPreparedItem, m_codeGraph);
}

void EditorApplication::DrawProjectSettings()
{
    EditorContext context = CreateEditorContext();
    m_projectSettingsPanel.Draw(
        context, m_projectFilePath, m_projectName, m_assetDirectory,
        m_startupScenePath, m_clangdPath, m_compilationDatabasePath,
        m_compilationDatabaseStatus, m_clangdSession, m_clangdSessionStatus,
        [this]() { return SaveProjectSettings(); });
}

void EditorApplication::DrawAssetBrowser()
{
    EditorContext context = CreateEditorContext();
    m_assetBrowserPanel.Draw(context, m_assetImportService, m_audio,
        m_audioPreviewSound, m_audioPreviewAssetId, m_selectedAssetId,
        m_assetSearch, m_assetTypeFilter, m_textureFilter, m_premultiplyAlpha,
        m_scriptImportSource, m_scenePath, m_startupScenePath, m_currentScenePath,
        m_sceneDirty,
        [this]() { RefreshAssets(); },
        [this]() { StopAudioPreview(); },
        [this]() { ClearPreviewTextures(); },
        [this]() { LoadSelectedTextureSettings(); },
        [this]() { OpenSelectedScriptSource(); },
        [this](const std::filesystem::path& path) { RequestLoadScene(path); },
        [this](const std::filesystem::path& path) { RequestNewScene(path); },
        [this]() { return SaveProjectSettings(); },
        [this]() { LoadScene(); },
        [this]() { return SaveScene(); });
}

SDL_Texture* EditorApplication::GetPreviewTexture(const AssetMetadata& metadata)
{
    const auto cached = m_previewTextures.find(metadata.assetId);
    if (cached != m_previewTextures.end())
    {
        return cached->second;
    }

    const auto resolvedPath = m_assetRegistry.GetDirectory().Resolve(metadata.source);
    if (!resolvedPath)
    {
        return nullptr;
    }

    const std::string utf8Path = PathToUtf8(*resolvedPath);
    SDL_Surface* surface = IMG_Load(utf8Path.c_str());
    if (surface == nullptr)
    {
        return nullptr;
    }

    SDL_Surface* uploadSurface = surface;
    if (metadata.texture.premultiplyAlpha)
    {
        uploadSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        if (uploadSurface == nullptr)
        {
            SDL_DestroySurface(surface);
            return nullptr;
        }

        if (SDL_MUSTLOCK(uploadSurface) && !SDL_LockSurface(uploadSurface))
        {
            SDL_DestroySurface(uploadSurface);
            SDL_DestroySurface(surface);
            return nullptr;
        }

        for (int y = 0; y < uploadSurface->h; ++y)
        {
            auto* row = static_cast<std::uint8_t*>(uploadSurface->pixels)
                      + static_cast<std::ptrdiff_t>(y) * uploadSurface->pitch;
            for (int x = 0; x < uploadSurface->w; ++x)
            {
                std::uint8_t* pixel = row + static_cast<std::ptrdiff_t>(x) * 4;
                const unsigned int alpha = pixel[3];
                pixel[0] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[0]) * alpha + 127U) / 255U);
                pixel[1] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[1]) * alpha + 127U) / 255U);
                pixel[2] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[2]) * alpha + 127U) / 255U);
            }
        }

        if (SDL_MUSTLOCK(uploadSurface))
        {
            SDL_UnlockSurface(uploadSurface);
        }
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, uploadSurface);
    if (uploadSurface != surface)
    {
        SDL_DestroySurface(uploadSurface);
    }
    SDL_DestroySurface(surface);

    if (texture == nullptr)
    {
        return nullptr;
    }

    const SDL_ScaleMode scaleMode = metadata.texture.filter == TextureFilter::Linear
        ? SDL_SCALEMODE_LINEAR
        : SDL_SCALEMODE_NEAREST;
    if (!SDL_SetTextureScaleMode(texture, scaleMode))
    {
        SDL_DestroyTexture(texture);
        return nullptr;
    }

    if (metadata.texture.premultiplyAlpha &&
        !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED))
    {
        SDL_DestroyTexture(texture);
        return nullptr;
    }

    m_previewTextures.emplace(metadata.assetId, texture);
    return texture;
}

void EditorApplication::StopAudioPreview()
{
    if (m_audioPreviewSound && m_audio.IsInitialized())
    {
        (void)m_audio.Stop(m_audioPreviewSound);
        (void)m_audio.UnloadSound(m_audioPreviewSound);
    }
    m_audioPreviewSound = {};
    m_audioPreviewAssetId.clear();
}

void EditorApplication::ClearPreviewTextures()
{
    for (const auto& [assetId, texture] : m_previewTextures)
    {
        (void)assetId;
        if (texture != nullptr)
        {
            SDL_DestroyTexture(texture);
        }
    }
    m_previewTextures.clear();
}

void EditorApplication::DrawViewport()
{
    EditorContext context = CreateEditorContext();
    EditorViewportState state{
        m_viewportCamera, m_uiInputRouter, m_selectedEntity, m_dragEntityId,
        m_dragStartMouseWorld, m_dragStartEntityPosition, m_dragGizmoAxis,
        m_draggingGizmoAxis, m_gizmoMode, m_gizmoLocalSpace, m_dragGizmoAxisIndex,
        m_snapTransforms, m_showPhysicsDebugOverlay, m_sceneDirty,
        m_positionSnap, m_rotationSnapDegrees, m_scaleSnap,
        m_draggingRotationGizmo, m_draggingScaleGizmo, m_viewportTransformChanged,
        m_dragStartEntityRotation, m_dragStartMouseAngle, m_dragStartEntityScale,
        [this](const AssetMetadata& metadata) { return GetPreviewTexture(metadata); },
        [this]() { MarkSceneDirty(); },
        [this]() { CommitViewportTransformHistory(); }
    };
    m_viewportPanel.Draw(context, state);
}

void EditorApplication::OpenContextualHelp(const std::string& topicId)
{
    m_showDocumentationCenter = true;
    std::snprintf(m_documentationSearch.data(), m_documentationSearch.size(), "%s", topicId.c_str());
    const auto pageIndex = m_knowledgeHub.FindPageById(topicId);
    if (!pageIndex)
    {
        m_documentationContent.clear();
        m_documentationError = "No documentation page is registered for topic ID: " + topicId;
        return;
    }
    m_selectedDocumentationPage = *pageIndex;
    std::string error;
    if (!m_knowledgeHub.ReadPage(m_selectedDocumentationPage, m_documentationContent, error))
        m_documentationError = std::move(error);
    else
        m_documentationError.clear();
}

Scene& EditorApplication::GetActiveScene()
{
    return m_isPlaying ? m_playScene : m_scene;
}

EditorContext EditorApplication::CreateEditorContext()
{
    return {
        GetActiveScene(),
        m_entitySelection,
        m_componentRegistry,
        m_assetRegistry,
        m_projectConfiguration,
        m_logger,
        m_statusMessage,
        m_isPlaying,
        GetActiveThemePalette()
    };
}

void EditorApplication::StartPlayMode()
{
    if (m_isPlaying) return;
    CommitPendingInspectorEdit();
    StopAudioPreview();
    m_uiInputRouter.Reset();
    m_playScene = m_scene.Clone();
    m_scriptRuntime = std::make_unique<LuaScriptRuntime>(m_assetRegistry);
    m_playScene.SetLogger(&m_runtimeLogger);
    m_playScene.Start(&m_audio, &m_assetRegistry, m_scriptRuntime.get());
    m_isPlaying = true;
    m_logger.Info("Scene", "Play Mode started");
    if (m_playScene.GetScriptDiagnostics().empty())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Play mode started: C++ components and Lua scripts are running");
    }
    else
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Play mode started with script diagnostic: %.190s",
            m_playScene.GetScriptDiagnostics().front().c_str());
    }
}

void EditorApplication::StopPlayMode()
{
    if (!m_isPlaying) return;
    m_playScene.Stop();
    m_scriptRuntime.reset();
    m_uiInputRouter.Reset();
    m_isPlaying = false;
    m_playScene.Clear();
    m_logger.Info("Scene", "Play Mode stopped");
    if (m_scene.FindEntity(m_selectedEntity) == nullptr) m_selectedEntity = 0;
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Play mode stopped: authoring scene restored unchanged");
}

void EditorApplication::CreateEntity()
{
    if (m_isPlaying) return;
    Entity& entity = m_scene.CreateEntity("Entity");
    m_entitySelection.SelectOnly(entity.GetId());
    m_selectedEntity = entity.GetId();
    MarkSceneDirty();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Created entity %llu", static_cast<unsigned long long>(m_selectedEntity));
}

void EditorApplication::DuplicateSelectedEntity()
{
    if (m_isPlaying || m_entitySelection.Empty()) return;
    const std::vector<EntityId> sourceIds = m_entitySelection.GetIds();
    std::vector<EntityId> duplicateIds;
    duplicateIds.reserve(sourceIds.size());
    for (EntityId id : sourceIds)
    {
        if (Entity* duplicate = m_scene.DuplicateEntity(id))
            duplicateIds.push_back(duplicate->GetId());
    }
    if (duplicateIds.empty()) return;
    m_entitySelection.SelectAll(duplicateIds);
    m_selectedEntity = m_entitySelection.Primary();
    MarkSceneDirty();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Duplicated %zu Entity/Entities", duplicateIds.size());
}

void EditorApplication::DeleteSelectedEntity()
{
    if (m_isPlaying || m_entitySelection.Empty()) return;
    const std::vector<EntityId> selectedIds = m_entitySelection.GetIds();
    std::size_t deletedCount = 0;
    for (EntityId id : selectedIds)
        if (m_scene.DestroyEntity(id)) ++deletedCount;
    if (deletedCount == 0) return;
    m_entitySelection.Clear();
    m_selectedEntity = 0;
    MarkSceneDirty();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Deleted %zu Entity/Entities", deletedCount);
}

void EditorApplication::SelectAllEntities()
{
    if (m_isPlaying) return;
    m_entitySelection.SelectAll(m_scene.GetEntityIds());
    m_selectedEntity = m_entitySelection.Primary();
}

void EditorApplication::PruneEntitySelection()
{
    m_entitySelection.Prune([this](EntityId id) { return m_scene.FindEntity(id) != nullptr; });
    m_selectedEntity = m_entitySelection.Primary();
}

bool EditorApplication::SaveScene()
{
    if (m_isPlaying) return false;
    CommitPendingInspectorEdit();
    const auto resolvedPath = ResolveProjectScenePath(
        m_projectFilePath, m_projectConfiguration, m_currentScenePath);
    if (!resolvedPath)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Current scene path must be a safe project-relative path");
        return false;
    }

    std::string error;
    if (SceneSerializer::Save(m_scene, *resolvedPath, &error, &m_componentRegistry))
    {
        std::string savedSnapshot;
        std::string snapshotError;
        if (SceneSerializer::SerializeToString(
                m_scene, savedSnapshot, &snapshotError, &m_componentRegistry))
        {
            (void)m_sceneUndoHistory.MarkClean(savedSnapshot);
        }
        else
        {
            m_logger.Warning("Undo", "Could not mark saved Scene history position clean: " + snapshotError);
        }
        m_sceneDirty = false;
        m_logger.Info("Scene", std::string("Saved scene: ") + PathToUtf8(m_currentScenePath));
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Saved scene: %.200s", PathToUtf8(m_currentScenePath).c_str());
        (void)m_assetRegistry.Scan();
        return true;
    }

    m_logger.Error("Scene", std::string("Scene save failed: ") + error);
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Save failed: %.220s", error.c_str());
    return false;
}

void EditorApplication::LoadScene()
{
    if (m_isPlaying) return;
    RequestLoadScene(PathFromUtf8(m_scenePath));
}

bool EditorApplication::LoadSceneFromPath(const std::filesystem::path& path)
{
    const auto resolvedPath = ResolveProjectScenePath(
        m_projectFilePath, m_projectConfiguration, path);
    if (!resolvedPath)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Scene path must be a safe project-relative path");
        return false;
    }

    Scene loadedScene;
    std::string error;
    if (!SceneSerializer::Load(loadedScene, *resolvedPath, &error, &m_componentRegistry))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Load failed: %.220s", error.c_str());
        return false;
    }

    m_scene = std::move(loadedScene);
    m_scene.SetLogger(&m_logger);
    m_currentScenePath = path;
    std::snprintf(m_scenePath, sizeof(m_scenePath), "%s", PathToUtf8(path).c_str());
    m_selectedEntity = 0;
    m_entitySelection.Clear();
    m_sceneDirty = false;
    ResetSceneHistory();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Loaded scene: %.200s", PathToUtf8(path).c_str());
    return true;
}

void EditorApplication::RequestNewScene(const std::filesystem::path& path)
{
    CommitPendingInspectorEdit();
    if (m_isPlaying) return;
    m_pendingSceneChange = 1;
    m_pendingScenePath = path;
    if (!m_sceneDirty) ApplyPendingSceneChange();
}

void EditorApplication::RequestLoadScene(const std::filesystem::path& path)
{
    CommitPendingInspectorEdit();
    if (m_isPlaying) return;
    m_pendingSceneChange = 2;
    m_pendingScenePath = path;
    if (!m_sceneDirty) ApplyPendingSceneChange();
}

void EditorApplication::ApplyPendingSceneChange()
{
    const int change = m_pendingSceneChange;
    const std::filesystem::path path = m_pendingScenePath;
    if (change == 1)
    {
        m_scene = Scene("Untitled Scene");
        m_scene.SetLogger(&m_logger);
        m_currentScenePath = path;
        m_selectedEntity = 0;
        m_entitySelection.Clear();
        m_sceneDirty = true;
        ResetSceneHistory();
        std::snprintf(m_scenePath, sizeof(m_scenePath), "%s", PathToUtf8(path).c_str());
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "New empty scene created (not saved yet)");
    }
    else if (change == 2)
    {
        (void)LoadSceneFromPath(path);
    }
    m_pendingSceneChange = 0;
    m_pendingScenePath.clear();
}

void EditorApplication::DrawUnsavedChangesModal()
{
    m_unsavedSceneDialogPanel.Draw(m_pendingSceneChange, m_pendingScenePath,
        [this]() { return SaveScene(); },
        [this]() { ApplyPendingSceneChange(); });
}

void EditorApplication::RequestExit()
{
    CommitPendingInspectorEdit();
    if (m_scriptSourceDirty || m_sceneDirty)
    {
        m_pendingScriptExit = true;
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Unsaved changes — save or discard before exiting");
        return;
    }
    m_isRunning = false;
}

void EditorApplication::DrawUnsavedScriptExitModal()
{
    if (!m_pendingScriptExit) return;
    ImGui::OpenPopup("Unsaved Changes");
    if (ImGui::BeginPopupModal("Unsaved Changes", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("EMBER has unsaved changes.");
        if (m_sceneDirty) ImGui::BulletText("Current Scene");
        if (m_scriptSourceDirty) ImGui::BulletText("Script Source Editor");
        ImGui::TextUnformatted("Save your changes before exiting?");
        if (ImGui::Button("Save and Exit", ImVec2(130.0F, 0.0F)))
        {
            if (m_isPlaying) StopPlayMode();
            if (m_sceneDirty) (void)SaveScene();
            if (m_scriptSourceDirty) SaveScriptSource();
            if (!m_sceneDirty && !m_scriptSourceDirty)
            {
                m_pendingScriptExit = false;
                m_isRunning = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Discard and Exit", ImVec2(130.0F, 0.0F)))
        {
            m_sceneDirty = false;
            m_scriptSourceDirty = false;
            m_hasScriptValidationResult = false;
            m_scriptValidationMessage.clear();
            m_scriptSourceBuffer.fill('\0');
            m_scriptSourceOriginal.clear();
            m_scriptSourceAssetId.clear();
            m_scriptSourcePath.clear();
            m_pendingScriptExit = false;
            m_isRunning = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(110.0F, 0.0F)))
        {
            m_pendingScriptExit = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void EditorApplication::CommitViewportTransformHistory()
{
    if (!m_viewportTransformChanged) return;
    m_viewportTransformChanged = false;
    MarkSceneDirty();
}

void EditorApplication::TrackInspectorEdit(bool changed)
{
    if (m_isPlaying) return;
    if (changed)
    {
        m_inspectorEditPending = true;
        m_sceneDirty = true;
    }
    if (ImGui::IsItemDeactivatedAfterEdit() || (changed && !ImGui::IsItemActive()))
        CommitPendingInspectorEdit();
}

void EditorApplication::CommitPendingInspectorEdit()
{
    if (!m_inspectorEditPending) return;
    m_inspectorEditPending = false;
    MarkSceneDirty();
}

void EditorApplication::MarkSceneDirty()
{
    m_inspectorEditPending = false;
    if (m_isPlaying) return;
    m_sceneDirty = true;
    std::string snapshot;
    std::string error;
    if (SceneSerializer::SerializeToString(m_scene, snapshot, &error, &m_componentRegistry))
    {
        if (m_sceneUndoHistory.GetEntryCount() == 0)
            m_sceneUndoHistory.Reset(snapshot);
        else
            (void)m_sceneUndoHistory.Record(snapshot);
        m_sceneDirty = !m_sceneUndoHistory.IsClean();
    }
    else
    {
        m_sceneDirty = true;
        m_logger.Warning("Undo", "Could not record Scene history snapshot: " + error);
    }
}

void EditorApplication::ResetSceneHistory()
{
    m_inspectorEditPending = false;
    std::string snapshot;
    std::string error;
    if (SceneSerializer::SerializeToString(m_scene, snapshot, &error, &m_componentRegistry))
    {
        m_sceneUndoHistory.Reset(snapshot);
        if (!m_sceneDirty)
            (void)m_sceneUndoHistory.MarkClean(snapshot);
    }
    else
    {
        m_sceneUndoHistory.Reset({});
        m_logger.Warning("Undo", "Could not initialize Scene history: " + error);
    }
}

void EditorApplication::UndoScene()
{
    if (m_isPlaying) return;
    CommitPendingInspectorEdit();
    const std::string* snapshot = m_sceneUndoHistory.Undo();
    if (snapshot == nullptr) return;

    Scene restored;
    std::string error;
    if (!SceneSerializer::LoadFromString(restored, *snapshot, &error, &m_componentRegistry))
    {
        (void)m_sceneUndoHistory.Redo();
        m_logger.Error("Undo", "Could not restore previous Scene snapshot: " + error);
        return;
    }

    restored.SetLogger(&m_logger);
    m_scene = std::move(restored);
    PruneEntitySelection();
    m_sceneDirty = !m_sceneUndoHistory.IsClean();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Undo completed");
}

void EditorApplication::RedoScene()
{
    if (m_isPlaying) return;
    CommitPendingInspectorEdit();
    const std::string* snapshot = m_sceneUndoHistory.Redo();
    if (snapshot == nullptr) return;

    Scene restored;
    std::string error;
    if (!SceneSerializer::LoadFromString(restored, *snapshot, &error, &m_componentRegistry))
    {
        (void)m_sceneUndoHistory.Undo();
        m_logger.Error("Undo", "Could not restore next Scene snapshot: " + error);
        return;
    }

    restored.SetLogger(&m_logger);
    m_scene = std::move(restored);
    PruneEntitySelection();
    m_sceneDirty = !m_sceneUndoHistory.IsClean();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Redo completed");
}

void EditorApplication::LoadStartupScene()
{
    if (m_projectConfiguration.startupScene.empty())
    {
        return;
    }

    const auto startupScene = ProjectConfigurationStore::ResolveStartupScene(
        m_projectFilePath, m_projectConfiguration);
    if (!startupScene)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Startup scene path is not a safe project-relative path");
        return;
    }

    std::error_code filesystemError;
    if (!std::filesystem::exists(*startupScene, filesystemError) || filesystemError)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Startup scene not found: %.190s", startupScene->string().c_str());
        return;
    }

    Scene loadedScene;
    std::string error;
    if (!SceneSerializer::Load(loadedScene, *startupScene, &error, &m_componentRegistry))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Startup scene load failed: %.180s", error.c_str());
        return;
    }

    m_scene = std::move(loadedScene);
    m_scene.SetLogger(&m_logger);
    m_selectedEntity = 0;
    m_entitySelection.Clear();
    m_sceneDirty = false;
    ResetSceneHistory();
    m_currentScenePath = m_projectConfiguration.startupScene;
    std::snprintf(m_scenePath, sizeof(m_scenePath), "%s",
        PathToUtf8(m_projectConfiguration.startupScene).c_str());
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Startup scene loaded: %.190s", startupScene->string().c_str());
}

void EditorApplication::OpenSelectedScriptSource()
{
    const AssetMetadata* selected = m_assetRegistry.Find(m_selectedAssetId);
    if (selected == nullptr || selected->type != AssetType::Script)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Select a Script asset first");
        return;
    }

    if (m_scriptSourceDirty && m_scriptSourceAssetId != selected->assetId)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Save the current Script before opening another asset");
        return;
    }
    if (m_scriptSourceAssetId == selected->assetId && !m_scriptSourcePath.empty())
    {
        m_showScriptSourceEditor = true;
        return;
    }

    const auto resolved = m_assetRegistry.GetDirectory().Resolve(selected->source);
    if (!resolved)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source path is invalid or outside the asset directory");
        return;
    }

    std::error_code filesystemError;
    const auto sourceSize = std::filesystem::file_size(*resolved, filesystemError);
    if (filesystemError || sourceSize > m_scriptSourceBuffer.size() - 1)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source is unavailable or exceeds the 64 KiB Editor limit");
        return;
    }

    std::ifstream source(*resolved, std::ios::binary);
    if (!source)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Could not open Script source");
        return;
    }
    // Read into a temporary buffer so a failed open/partial read cannot corrupt
    // the currently displayed Script source or its dirty-state snapshot.
    std::array<char, 65536> openedBuffer{};
    source.read(openedBuffer.data(), static_cast<std::streamsize>(sourceSize));
    if (source.gcount() != static_cast<std::streamsize>(sourceSize) || source.bad())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Could not read complete Script source");
        return;
    }
    const auto sourceEnd = openedBuffer.begin() +
        static_cast<std::ptrdiff_t>(sourceSize);
    if (std::find(openedBuffer.begin(), sourceEnd, '\0') != sourceEnd)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source contains a NUL byte and cannot be opened as text");
        return;
    }
    openedBuffer[static_cast<std::size_t>(sourceSize)] = '\0';
    m_scriptSourceBuffer = openedBuffer;
    m_scriptSourceOriginal.assign(openedBuffer.data(), static_cast<std::size_t>(sourceSize));
    m_scriptSourceAssetId = selected->assetId;
    m_scriptSourcePath = selected->source;
    m_scriptSourceDirty = false;
    m_hasScriptValidationResult = false;
    m_scriptValidationMessage.clear();
    m_showScriptSourceEditor = true;
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Opened Script source: %.180s", selected->assetId.c_str());
}

void EditorApplication::ReloadScriptSourceFromDisk()
{
    if (m_scriptSourceAssetId.empty() || m_scriptSourcePath.empty())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "No Script source is open");
        return;
    }
    if (m_scriptSourceDirty)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Discard unsaved edits before reloading from disk");
        return;
    }
    const AssetMetadata* metadata = m_assetRegistry.Find(m_scriptSourceAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Script ||
        metadata->source != m_scriptSourcePath)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script asset changed or is no longer indexed; refresh before reloading");
        return;
    }
    const auto resolved = m_assetRegistry.GetDirectory().Resolve(m_scriptSourcePath);
    if (!resolved)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source path is invalid or outside the asset directory");
        return;
    }
    std::error_code filesystemError;
    const auto sourceSize = std::filesystem::file_size(*resolved, filesystemError);
    if (filesystemError || sourceSize > m_scriptSourceBuffer.size() - 1)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source is unavailable or exceeds the 64 KiB Editor limit");
        return;
    }
    std::ifstream source(*resolved, std::ios::binary);
    if (!source)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Could not open Script source");
        return;
    }
    std::array<char, 65536> reloadedBuffer{};
    source.read(reloadedBuffer.data(), static_cast<std::streamsize>(sourceSize));
    if (source.gcount() != static_cast<std::streamsize>(sourceSize) || source.bad())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Could not read complete Script source");
        return;
    }
    reloadedBuffer[static_cast<std::size_t>(sourceSize)] = '\0';
    m_scriptSourceBuffer = reloadedBuffer;
    m_scriptSourceOriginal.assign(reloadedBuffer.data(), static_cast<std::size_t>(sourceSize));
    m_hasScriptValidationResult = false;
    m_scriptValidationMessage.clear();
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Reloaded Script source from disk: %.160s", m_scriptSourceAssetId.c_str());
}

void EditorApplication::ValidateScriptSource()
{
    if (m_scriptSourceAssetId.empty() || m_scriptSourcePath.empty())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "No Script source is open");
        return;
    }
    const AssetMetadata* metadata = m_assetRegistry.Find(m_scriptSourceAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Script ||
        metadata->source != m_scriptSourcePath)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script asset changed or is no longer indexed; refresh before validating");
        return;
    }
    if (metadata->scriptLanguage != "lua")
    {
        m_hasScriptValidationResult = false;
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "No validator is available for Script language: %.150s",
            metadata->scriptLanguage.c_str());
        return;
    }

    const std::size_t sourceLength =
        std::char_traits<char>::length(m_scriptSourceBuffer.data());
    m_scriptValidationSucceeded = LuaScriptRuntime::ValidateSource(
        std::string_view(m_scriptSourceBuffer.data(), sourceLength),
        m_scriptSourcePath.generic_string(), &m_scriptValidationMessage,
        &m_scriptValidationLine, &m_scriptValidationColumn);
    m_hasScriptValidationResult = true;
    if (m_scriptValidationSucceeded)
    {
        m_scriptValidationLine = 0;
        m_scriptValidationColumn = 0;
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script syntax is valid: %.170s", m_scriptSourceAssetId.c_str());
    }
    else
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script syntax error at line %zu, column %zu",
            m_scriptValidationLine, m_scriptValidationColumn);
    }
}

void EditorApplication::SaveScriptSource()
{
    if (m_scriptSourceAssetId.empty() || m_scriptSourcePath.empty())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "No Script source is open");
        return;
    }
    if (m_isPlaying)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Stop Play Mode before saving Script source");
        return;
    }

    const AssetMetadata* metadata = m_assetRegistry.Find(m_scriptSourceAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Script ||
        metadata->source != m_scriptSourcePath)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script asset changed or is no longer indexed; refresh before saving");
        return;
    }

    const auto resolved = m_assetRegistry.GetDirectory().Resolve(m_scriptSourcePath);
    if (!resolved)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source path is invalid or outside the asset directory");
        return;
    }

    // Refuse to overwrite a file that changed outside the Editor since it was opened/saved.
    std::ifstream currentSource(*resolved, std::ios::binary);
    if (!currentSource)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Could not verify Script source before saving");
        return;
    }
    std::error_code diskSizeError;
    const auto diskSize = std::filesystem::file_size(*resolved, diskSizeError);
    if (diskSizeError || diskSize > m_scriptSourceBuffer.size() - 1)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source changed or exceeds the 64 KiB Editor limit; reload before saving");
        return;
    }
    std::array<char, 65536> diskBuffer{};
    currentSource.read(diskBuffer.data(), static_cast<std::streamsize>(diskSize));
    const bool readComplete =
        currentSource.gcount() == static_cast<std::streamsize>(diskSize) && !currentSource.bad();
    const int trailingByte = readComplete ? currentSource.peek() : std::char_traits<char>::eof();
    const std::string diskContents(diskBuffer.data(),
        static_cast<std::size_t>(std::max<std::streamsize>(0, currentSource.gcount())));
    if (!readComplete || trailingByte != std::char_traits<char>::eof() ||
        diskContents != m_scriptSourceOriginal)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Script source changed on disk; discard edits and reload before saving");
        return;
    }

    const std::size_t sourceLength = std::char_traits<char>::length(m_scriptSourceBuffer.data());
    const std::string_view editedSource(m_scriptSourceBuffer.data(), sourceLength);
    if (!ember::WriteFileAtomically(*resolved, editedSource))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Could not atomically replace Script source; original file was preserved");
        return;
    }

    m_scriptSourceOriginal.assign(editedSource);
    m_scriptSourceDirty = false;
    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
        "Saved Script source: %.180s", m_scriptSourceAssetId.c_str());
}

void EditorApplication::RefreshAssets()
{
    StopAudioPreview();
    ClearPreviewTextures();
    const bool scanSucceeded = m_assetRegistry.Scan();
    const bool importScanSucceeded = m_assetImportService.Scan();
    if (!m_selectedAssetId.empty() && m_assetRegistry.Find(m_selectedAssetId) == nullptr)
    {
        m_selectedAssetId.clear();
        m_importSettingsAssetId.clear();
    }

    if (scanSucceeded && importScanSucceeded)
    {
        m_logger.Info("Assets", "Asset scan completed");
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Asset scan complete: %zu assets, %zu diagnostics",
            m_assetRegistry.GetAssetCount(), m_assetRegistry.GetDiagnostics().size());
    }
    else
    {
        const auto& diagnostics = m_assetRegistry.GetDiagnostics();
        const char* reason = diagnostics.empty() ? "Asset scan failed." : diagnostics.front().message.c_str();
        m_logger.Error("Assets", reason);
        std::snprintf(m_statusMessage, sizeof(m_statusMessage), "Asset scan failed: %.210s", reason);
    }
}


void EditorApplication::LoadInputSettings()
{
    m_projectLoadFailed = false;
    std::string error;
    auto loaded = ProjectConfigurationStore::Load(m_projectFilePath, &error);
    if (!loaded)
    {
        // A missing project file is a first-run case. Other invalid files are
        // preserved so the editor never silently overwrites user data.
        if (std::filesystem::exists(m_projectFilePath))
        {
            m_projectLoadFailed = true;
            std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                "Project settings could not be loaded; saving is disabled: %.160s",
                error.c_str());
            return;
        }

        m_projectConfiguration = ProjectConfiguration{};
        std::snprintf(m_projectName, sizeof(m_projectName), "%s", m_projectConfiguration.name.c_str());
        std::snprintf(m_assetDirectory, sizeof(m_assetDirectory), "%s", PathToUtf8(m_projectConfiguration.assetDirectory).c_str());
        m_startupScenePath[0] = '\0';
        m_inputMap = InputMap::CreateDefaultMovementMap();
        (void)SaveInputSettings();
        return;
    }

    m_projectConfiguration = std::move(*loaded);
    std::snprintf(m_projectName, sizeof(m_projectName), "%s", m_projectConfiguration.name.c_str());
    std::snprintf(m_assetDirectory, sizeof(m_assetDirectory), "%s", PathToUtf8(m_projectConfiguration.assetDirectory).c_str());
    std::snprintf(m_startupScenePath, sizeof(m_startupScenePath), "%s",
        PathToUtf8(m_projectConfiguration.startupScene).c_str());
    std::snprintf(m_clangdPath, sizeof(m_clangdPath), "%s",
        PathToUtf8(m_projectConfiguration.clangdExecutablePath).c_str());
    std::snprintf(m_compilationDatabasePath, sizeof(m_compilationDatabasePath), "%s",
        PathToUtf8(m_projectConfiguration.compilationDatabasePath).c_str());

    const auto resolvedAssetDirectory = ProjectConfigurationStore::ResolveAssetDirectory(
        m_projectFilePath, m_projectConfiguration);
    if (resolvedAssetDirectory)
    {
        m_assetRegistry = AssetRegistry(*resolvedAssetDirectory);
        m_assetImportService = AssetImportService(*resolvedAssetDirectory);
    }
    else
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Asset directory is invalid; using default asset root");
    }
    if (!m_projectConfiguration.inputBindingsConfigured)
    {
        m_inputMap = InputMap::CreateDefaultMovementMap();
    }
    else
    {
        InputMap loadedMap;
        for (const auto& [action, keys] : m_projectConfiguration.inputBindings)
        {
            for (const std::int32_t key : keys)
            {
                if (!loadedMap.BindAction(action, static_cast<SDL_Scancode>(key)))
                {
                    std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                        "Invalid input binding ignored: %.180s", action.c_str());
                }
            }
        }
        m_inputMap = std::move(loadedMap);
    }

    m_customInputActions.clear();
    for (const auto& [action, keys] : m_projectConfiguration.inputBindings)
    {
        (void)keys;
        if (action != "MoveLeft" && action != "MoveRight" &&
            action != "MoveUp" && action != "MoveDown")
        {
            m_customInputActions.push_back(action);
            (void)m_inputMap.CreateAction(action);
        }
    }
}

bool EditorApplication::SaveInputSettings()
{
    if (m_projectLoadFailed)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Project save blocked because the existing project file failed to load");
        return false;
    }
    m_projectConfiguration.inputBindings.clear();
    m_projectConfiguration.inputBindingsConfigured = true;
    for (const auto& [action, keys] : m_inputMap.GetAllBindings())
    {
        auto& storedKeys = m_projectConfiguration.inputBindings[action];
        for (const SDL_Scancode key : keys)
        {
            storedKeys.push_back(static_cast<std::int32_t>(key));
        }
    }
    for (const std::string& action : m_customInputActions)
    {
        m_projectConfiguration.inputBindings.try_emplace(action);
    }

    std::string error;
    if (!ProjectConfigurationStore::Save(
            m_projectFilePath, m_projectConfiguration, &error))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Input settings save failed: %.190s", error.c_str());
        return false;
    }
    return true;
}

bool EditorApplication::SaveProjectSettings()
{
    if (m_projectLoadFailed)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Project save blocked; restore or repair the project file first");
        return false;
    }
    const std::string name = m_projectName;
    const std::filesystem::path assetDirectory = PathFromUtf8(m_assetDirectory);
    const std::filesystem::path startupScene = PathFromUtf8(m_startupScenePath);
    if (name.empty())
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Project name must not be empty");
        return false;
    }

    ProjectConfiguration candidate = m_projectConfiguration;
    candidate.name = name;
    candidate.assetDirectory = assetDirectory;
    candidate.startupScene = startupScene;
    candidate.clangdExecutablePath = PathFromUtf8(m_clangdPath);
    candidate.compilationDatabasePath = PathFromUtf8(m_compilationDatabasePath);

    // Validate every project path before SaveInputSettings writes the file.
    const auto resolvedAssetDirectory = ProjectConfigurationStore::ResolveAssetDirectory(
        m_projectFilePath, candidate);
    if (!resolvedAssetDirectory)
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Asset directory must be a safe relative path");
        return false;
    }
    if (!startupScene.empty() &&
        !ProjectConfigurationStore::ResolveStartupScene(m_projectFilePath, candidate))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Startup scene must be a safe relative path");
        return false;
    }

    if (!candidate.compilationDatabasePath.empty() &&
        !ProjectConfigurationStore::ResolveCompilationDatabase(m_projectFilePath, candidate))
    {
        std::snprintf(m_statusMessage, sizeof(m_statusMessage),
            "Compilation database must be a safe project-relative path");
        return false;
    }

    const ProjectConfiguration previous = m_projectConfiguration;
    m_projectConfiguration = std::move(candidate);
    if (!SaveInputSettings())
    {
        m_projectConfiguration = previous;
        return false;
    }

    m_assetRegistry = AssetRegistry(*resolvedAssetDirectory);
    m_assetImportService = AssetImportService(*resolvedAssetDirectory);
    if (!startupScene.empty())
    {
        const auto resolvedStartupScene = ProjectConfigurationStore::ResolveStartupScene(
            m_projectFilePath, m_projectConfiguration);
        if (resolvedStartupScene)
        {
            std::snprintf(m_scenePath, sizeof(m_scenePath), "%s",
                PathToUtf8(m_projectConfiguration.startupScene).c_str());
        }
    }
    RefreshAssets();
    return true;
}

void EditorApplication::LoadSelectedTextureSettings()
{
    m_importSettingsAssetId = m_selectedAssetId;
    const AssetMetadata* metadata = m_assetImportService.FindAsset(m_selectedAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Texture)
    {
        m_textureFilter = 0;
        m_premultiplyAlpha = false;
        return;
    }

    m_textureFilter = metadata->texture.filter == TextureFilter::Linear ? 1 : 0;
    m_premultiplyAlpha = metadata->texture.premultiplyAlpha;
}
} // namespace ember
