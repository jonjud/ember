#pragma once

#include <filesystem>
#include <functional>

namespace ember
{
class EditorUnsavedSceneDialogPanel
{
public:
    void Draw(int& pendingSceneChange, std::filesystem::path& pendingScenePath,
        const std::function<bool()>& saveScene,
        const std::function<void()>& applyPendingSceneChange);
};
} // namespace ember
