#pragma once

#include <SDL3/SDL.h>
#include <functional>

namespace ember
{
struct EditorKeyboardShortcutActions
{
    std::function<void()> showDocumentation;
    std::function<void()> selectAll;
    std::function<void()> undo;
    std::function<void()> redo;
    std::function<void()> saveScene;
    std::function<void()> startPlayMode;
    std::function<void()> stopPlayMode;
    std::function<void()> duplicateSelection;
    std::function<void()> deleteSelection;
};

// Dispatches Editor shortcuts after ImGui has had first refusal.
class EditorKeyboardShortcutProcessor
{
public:
    [[nodiscard]] static bool Process(const SDL_KeyboardEvent& key,
        bool keyboardCaptured, bool isPlaying,
        const EditorKeyboardShortcutActions& actions);
};
} // namespace ember
