#pragma once

#include "Engine/Platform/InputMap.hpp"

#include <SDL3/SDL.h>

#include <functional>
#include <string>

namespace ember
{
// Handles the keyboard-capture phase of Input Settings rebinding.
// The Editor retains ownership of the live InputMap and persistence.
class EditorInputBindingController
{
public:
    [[nodiscard]] static bool ProcessRebindKey(
        const SDL_KeyboardEvent& key,
        std::string& rebindAction,
        InputMap& inputMap,
        bool replaceActionOnRebind,
        const std::function<bool()>& saveInputSettings,
        std::string& statusMessage);
};
} // namespace ember
