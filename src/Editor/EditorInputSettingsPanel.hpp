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
        bool& replaceActionOnRebind, char (&newInputActionName)[64],
        char (&renamedInputActionName)[64], std::string& selectedCustomInputAction,
        const std::function<bool()>& saveInputSettings);
};
} // namespace ember
