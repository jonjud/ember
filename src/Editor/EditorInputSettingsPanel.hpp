#pragma once

#include "Editor/EditorContext.hpp"
#include "Engine/Platform/InputMap.hpp"

#include <functional>
#include <string>
#include <vector>

namespace ember
{
class EditorInputSettingsPanel
{
public:
    void Draw(EditorContext& context, InputMap& inputMap,
        std::vector<std::string>& customInputActions, std::string& rebindAction,
        bool& replaceActionOnRebind, std::string& newInputActionName,
        std::string& renamedInputActionName, std::string& selectedCustomInputAction,
        const std::function<bool()>& saveInputSettings);
};
} // namespace ember
