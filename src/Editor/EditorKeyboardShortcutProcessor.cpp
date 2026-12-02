#include "Editor/EditorKeyboardShortcutProcessor.hpp"

namespace ember
{
bool EditorKeyboardShortcutProcessor::Process(const SDL_KeyboardEvent& key,
    bool keyboardCaptured, bool isPlaying,
    const EditorKeyboardShortcutActions& actions)
{
    if (keyboardCaptured) return false;
    const bool control = (key.mod & SDL_KMOD_CTRL) != 0;
    const bool shift = (key.mod & SDL_KMOD_SHIFT) != 0;

    if (key.key == SDLK_F1)
    {
        if (actions.showDocumentation) actions.showDocumentation();
    }
    else if (!isPlaying && control && key.key == SDLK_A)
    {
        if (actions.selectAll) actions.selectAll();
    }
    else if (!isPlaying && control && key.key == SDLK_Z && shift)
    {
        if (actions.redo) actions.redo();
    }
    else if (!isPlaying && control && key.key == SDLK_Z)
    {
        if (actions.undo) actions.undo();
    }
    else if (!isPlaying && control && key.key == SDLK_Y)
    {
        if (actions.redo) actions.redo();
    }
    else if (!isPlaying && control && key.key == SDLK_S)
    {
        if (actions.saveScene) actions.saveScene();
    }
    else if (key.key == SDLK_F5 && shift)
    {
        if (actions.stopPlayMode) actions.stopPlayMode();
    }
    else if (key.key == SDLK_F5)
    {
        if (actions.startPlayMode) actions.startPlayMode();
    }
    else if (!isPlaying && control && key.key == SDLK_D)
    {
        if (actions.duplicateSelection) actions.duplicateSelection();
    }
    else if (!isPlaying && key.key == SDLK_DELETE)
    {
        if (actions.deleteSelection) actions.deleteSelection();
    }
    else return false;

    return true;
}
} // namespace ember
