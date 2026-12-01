#pragma once

#include <functional>

namespace ember
{
class EditorUnsavedScriptExitDialogPanel
{
public:
    void Draw(bool& pendingExit, bool sceneDirty, bool scriptSourceDirty,
        const std::function<bool()>& saveAndExit,
        const std::function<void()>& discardAndExit,
        const std::function<void()>& cancel);
};
} // namespace ember
