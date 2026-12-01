#include "Editor/EditorEventProcessor.hpp"

#include <imgui_impl_sdl3.h>

namespace ember
{
void EditorEventProcessor::Process(
    SDL_Window* window,
    const QuitHandler& onQuit,
    const KeyDownHandler& onKeyDown) const
{
    if (window == nullptr)
    {
        return;
    }

    const Uint32 windowId = SDL_GetWindowID(window);
    SDL_Event event{};
    while (SDL_PollEvent(&event))
    {
        ImGui_ImplSDL3_ProcessEvent(&event);

        if (event.type == SDL_EVENT_QUIT ||
            (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
             event.window.windowID == windowId))
        {
            if (onQuit)
            {
                onQuit();
            }
        }
        else if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
        {
            if (onKeyDown)
            {
                onKeyDown(event.key);
            }
        }
    }
}
} // namespace ember
