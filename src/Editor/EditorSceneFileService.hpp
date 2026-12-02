#pragma once

#include "Engine/Project/ProjectConfiguration.hpp"
#include "Engine/Scene/Scene.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
class ComponentRegistry;

// Owns safe project-relative Scene path resolution and Scene serialization.
// EditorApplication retains dirty-state, selection, history and user feedback.
class EditorSceneFileService
{
public:
    [[nodiscard]] static std::optional<std::filesystem::path> ResolvePath(
        const std::filesystem::path& projectFilePath,
        const ProjectConfiguration& projectConfiguration,
        const std::filesystem::path& scenePath);

    [[nodiscard]] static bool Save(const Scene& scene,
        const std::filesystem::path& resolvedPath,
        const ComponentRegistry& registry, std::string& error);

    [[nodiscard]] static std::optional<Scene> Load(
        const std::filesystem::path& resolvedPath,
        const ComponentRegistry& registry, std::string& error);
};
} // namespace ember
