#pragma once

#include "Engine/Scene/Scene.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
class ComponentRegistry;
struct ProjectConfiguration;

struct EditorStartupSceneWorkflowResult
{
    enum class Status
    {
        NoStartupScene,
        InvalidPath,
        NotFound,
        Failed,
        Loaded
    };

    Status status = Status::Failed;
    std::optional<std::filesystem::path> resolvedPath;
    std::optional<Scene> scene;
    std::string error;
    std::string statusMessage;
};

// Resolves the configured project-relative startup scene and loads it without
// mutating EditorApplication state.
class EditorStartupSceneWorkflow
{
public:
    [[nodiscard]] static EditorStartupSceneWorkflowResult Load(
        const std::filesystem::path& projectFilePath,
        const ProjectConfiguration& configuration,
        const ComponentRegistry& componentRegistry);
};
} // namespace ember
