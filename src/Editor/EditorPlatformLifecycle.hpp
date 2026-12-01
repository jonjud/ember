#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <string>

namespace ember
{
class EditorPlatformLifecycle
{
public:
    EditorPlatformLifecycle() = default;
    ~EditorPlatformLifecycle();

    EditorPlatformLifecycle(const EditorPlatformLifecycle&) = delete;
    EditorPlatformLifecycle& operator=(const EditorPlatformLifecycle&) = delete;

    [[nodiscard]] bool InitializeSDL(std::string& error);
    [[nodiscard]] bool CreateWindowAndRenderer(
        const std::string& title, int width, int height, std::string& error);
    [[nodiscard]] bool InitializeImGui(
        const std::function<void(float)>& configure, std::string& error);
    void Shutdown() noexcept;

    [[nodiscard]] SDL_Window* GetWindow() const noexcept { return m_window; }
    [[nodiscard]] SDL_Renderer* GetRenderer() const noexcept { return m_renderer; }

private:
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    bool m_sdlInitialized = false;
    bool m_imguiContextCreated = false;
    bool m_imguiPlatformInitialized = false;
    bool m_imguiRendererInitialized = false;
};
} // namespace ember
