#pragma once

#include "Engine/Scene/Scene.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace ember
{
class ComponentRegistry;

struct EditorStartupSceneLoadResult
{
    enum class Status
    {
        Loaded,
        NotFound,
        Failed
    };

    Status status = Status::Failed;
    std::optional<Scene> scene;
    std::string error;
};

class EditorStartupSceneService
{
public:
    [[nodiscard]] static EditorStartupSceneLoadResult Load(
        const std::filesystem::path& path,
        const ComponentRegistry& componentRegistry);
};
} // namespace ember
