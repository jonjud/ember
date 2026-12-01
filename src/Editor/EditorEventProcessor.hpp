#pragma once

#include <SDL3/SDL.h>

#include <functional>

namespace ember
{
class EditorEventProcessor
{
public:
    using QuitHandler = std::function<void()>;
    using KeyDownHandler = std::function<void(const SDL_KeyboardEvent&)>;

    void Process(
        SDL_Window* window,
        const QuitHandler& onQuit,
        const KeyDownHandler& onKeyDown) const;
};
} // namespace ember
