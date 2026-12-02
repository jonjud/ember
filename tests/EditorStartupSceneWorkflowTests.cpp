#include "Editor/EditorStartupSceneWorkflow.hpp"

#include "Engine/Project/ProjectConfiguration.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/SceneSerializer.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << message << '\n';
    }
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember_editor_startup_scene_workflow_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root / "assets", filesystemError);
    if (filesystemError)
    {
        std::cerr << "Could not create test directory: " << filesystemError.message() << '\n';
        return 1;
    }

    const auto projectFile = root / "game.emberproject";
    ember::ProjectConfiguration configuration;
    ember::ComponentRegistry registry;

    auto noStartup = ember::EditorStartupSceneWorkflow::Load(
        projectFile, configuration, registry);
    Check(noStartup.status ==
        ember::EditorStartupSceneWorkflowResult::Status::NoStartupScene,
        "Projects without a startup scene are accepted");

    configuration.startupScene = "../outside.emberscene";
    auto unsafe = ember::EditorStartupSceneWorkflow::Load(
        projectFile, configuration, registry);
    Check(unsafe.status ==
        ember::EditorStartupSceneWorkflowResult::Status::InvalidPath &&
        !unsafe.resolvedPath,
        "Unsafe project-relative startup paths are rejected");

    configuration.startupScene = "assets/missing.emberscene";
    auto missing = ember::EditorStartupSceneWorkflow::Load(
        projectFile, configuration, registry);
    Check(missing.status ==
        ember::EditorStartupSceneWorkflowResult::Status::NotFound &&
        missing.resolvedPath.has_value(),
        "Missing startup scenes retain their resolved path and distinct status");

    const auto scenePath = root / "assets" / "startup.emberscene";
    ember::Scene source("Startup Scene");
    source.CreateEntity("Player");
    std::string saveError;
    Check(ember::SceneSerializer::Save(source, scenePath, &saveError, &registry),
        "Fixture startup scene is serialized");
    configuration.startupScene = "assets/startup.emberscene";
    auto loaded = ember::EditorStartupSceneWorkflow::Load(
        projectFile, configuration, registry);
    Check(loaded.status == ember::EditorStartupSceneWorkflowResult::Status::Loaded &&
        loaded.scene.has_value() && loaded.resolvedPath == scenePath,
        "Configured startup scene resolves and loads");
    Check(loaded.scene && loaded.scene->GetName() == "Startup Scene" &&
        loaded.scene->GetEntityCount() == 1,
        "Loaded startup scene preserves scene data");

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All startup scene workflow tests passed.\n";
    return 0;
}
