#pragma once

#include "Engine/Scene/ComponentRegistry.hpp"

#include <string>

namespace ember
{
[[nodiscard]] bool RegisterEditorComponents(
    ComponentRegistry& registry, std::string* error = nullptr);
} // namespace ember
