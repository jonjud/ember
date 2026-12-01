#include "Editor/EditorPlatformLifecycle.hpp"

#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>

namespace ember
{
EditorPlatformLifecycle::~EditorPlatformLifecycle()
{
    Shutdown();
}

bool EditorPlatformLifecycle::InitializeSDL(std::string& error)
{
    if (m_sdlInitialized) return true;
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        error = std::string("SDL initialization failed: ") + SDL_GetError();
        return false;
    }
    m_sdlInitialized = true;
    return true;
}

bool EditorPlatformLifecycle::CreateWindowAndRenderer(
    const std::string& title, int width, int height, std::string& error)
{
    if (!m_sdlInitialized)
    {
        error = "Cannot create the Editor window before SDL is initialized";
        return false;
    }
    if (m_window != nullptr || m_renderer != nullptr)
    {
        error = "Editor platform window has already been created";
        return false;
    }
    m_window = SDL_CreateWindow(title.c_str(), width, height, SDL_WINDOW_RESIZABLE);
    if (m_window == nullptr)
    {
        error = std::string("Window creation failed: ") + SDL_GetError();
        return false;
    }
    m_renderer = SDL_CreateRenderer(m_window, nullptr);
    if (m_renderer == nullptr)
    {
        error = std::string("Renderer creation failed: ") + SDL_GetError();
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
        return false;
    }
    (void)SDL_SetRenderVSync(m_renderer, 1);
    return true;
}

bool EditorPlatformLifecycle::InitializeImGui(
    const std::function<void(float)>& configure, std::string& error)
{
    if (m_window == nullptr || m_renderer == nullptr)
    {
        error = "Cannot initialize ImGui before the Editor window and renderer";
        return false;
    }
    if (m_imguiContextCreated)
    {
        error = "ImGui context has already been created";
        return false;
    }
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    m_imguiContextCreated = ImGui::GetCurrentContext() != nullptr;
    if (!m_imguiContextCreated)
    {
        error = "ImGui context creation failed";
        return false;
    }
    const float dpiScale = std::max(SDL_GetWindowDisplayScale(m_window), 1.0F);
    if (configure) configure(dpiScale);
    if (!ImGui_ImplSDL3_InitForSDLRenderer(m_window, m_renderer))
    {
        error = "ImGui SDL3 platform initialization failed";
        return false;
    }
    m_imguiPlatformInitialized = true;
    if (!ImGui_ImplSDLRenderer3_Init(m_renderer))
    {
        error = "ImGui SDL renderer initialization failed";
        return false;
    }
    m_imguiRendererInitialized = true;
    return true;
}

void EditorPlatformLifecycle::Shutdown() noexcept
{
    if (m_imguiRendererInitialized)
    {
        ImGui_ImplSDLRenderer3_Shutdown();
        m_imguiRendererInitialized = false;
    }
    if (m_imguiPlatformInitialized)
    {
        ImGui_ImplSDL3_Shutdown();
        m_imguiPlatformInitialized = false;
    }
    if (m_imguiContextCreated)
    {
        ImGui::DestroyContext();
        m_imguiContextCreated = false;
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
    if (m_sdlInitialized)
    {
        SDL_Quit();
        m_sdlInitialized = false;
    }
}
} // namespace ember
