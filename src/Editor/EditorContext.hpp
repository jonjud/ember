#pragma once

#include "Engine/Core/Logger.hpp"
#include "Engine/Resources/AssetRegistry.hpp"
#include "Engine/Project/ProjectConfiguration.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/Scene.hpp"
#include "Editor/EntitySelection.hpp"
#include "Editor/EditorTheme.hpp"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace ember
{
// Shared, non-owning state exposed to Editor panels. The application remains
// the owner; panels receive this context by reference and must not outlive it.
inline void SetEditorStatusMessage(std::string& statusMessage, const char* format, ...)
{
    char buffer[256]{};
    va_list arguments;
    va_start(arguments, format);
    (void)std::vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    statusMessage.assign(buffer);
}

struct EditorContext
{
    Scene& scene;
    EntitySelection& selection;
    ComponentRegistry& componentRegistry;
    AssetRegistry& assetRegistry;
    ProjectConfiguration& projectConfiguration;
    Logger& logger;
    std::string& statusMessage;
    bool isPlaying;
    EditorThemePalette themePalette;
};
} // namespace ember
