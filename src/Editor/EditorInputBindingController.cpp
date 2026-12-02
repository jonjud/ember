#include "Editor/EditorInputBindingController.hpp"

#include <algorithm>
#include <cstdio>
#include <utility>

namespace ember
{
namespace
{
std::string FindConflictingAction(
    const InputMap& inputMap, SDL_Scancode key, const std::string& ignoredAction)
{
    for (const auto& [action, keys] : inputMap.GetAllBindings())
    {
        if (action == ignoredAction) continue;
        if (std::find(keys.begin(), keys.end(), key) != keys.end()) return action;
    }
    return {};
}

void SetStatus(std::string& statusMessage, const char* format, const char* value = nullptr)
{
    char buffer[256]{};
    if (value != nullptr)
        (void)std::snprintf(buffer, sizeof(buffer), format, value);
    else
        (void)std::snprintf(buffer, sizeof(buffer), "%s", format);
    statusMessage.assign(buffer);
}
}

bool EditorInputBindingController::ProcessRebindKey(
    const SDL_KeyboardEvent& key,
    std::string& rebindAction,
    InputMap& inputMap,
    bool replaceActionOnRebind,
    const std::function<bool()>& saveInputSettings,
    std::string& statusMessage)
{
    if (rebindAction.empty()) return false;

    if (key.scancode == SDL_SCANCODE_ESCAPE)
    {
        rebindAction.clear();
        SetStatus(statusMessage, "Key binding cancelled");
    }
    else if (key.scancode != SDL_SCANCODE_UNKNOWN)
    {
        const std::string action = rebindAction;
        InputMap candidate = inputMap;
        if (replaceActionOnRebind)
            candidate.ClearAction(action);

        const std::string conflict =
            FindConflictingAction(candidate, key.scancode, action);
        const char* keyName = SDL_GetScancodeName(key.scancode);
        bool added = false;
        if (!conflict.empty())
        {
            SetStatus(statusMessage, "Key already belongs to %.150s", conflict.c_str());
        }
        else
        {
            added = candidate.BindAction(action, key.scancode);
            if (added)
            {
                inputMap = std::move(candidate);
                char message[256]{};
                (void)std::snprintf(message, sizeof(message), "Bound %.100s to %.100s",
                    action.c_str(), keyName != nullptr && keyName[0] != '\0'
                        ? keyName : "Unknown");
                statusMessage.assign(message);
            }
            else
            {
                SetStatus(statusMessage, "That key is already bound to this action");
            }
        }

        rebindAction.clear();
        if (added && saveInputSettings && !saveInputSettings())
            SetStatus(statusMessage, "Binding changed but project settings could not be saved");
    }
    return true;
}
} // namespace ember
