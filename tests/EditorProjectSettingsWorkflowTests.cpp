#include "Editor/EditorProjectSettingsWorkflow.hpp"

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
        "ember_editor_project_settings_workflow_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root, filesystemError);
    if (filesystemError)
    {
        std::cerr << "Could not create test directory: " << filesystemError.message() << '\n';
        return 1;
    }

    const auto projectFile = root / "game.emberproject";
    auto loaded = ember::EditorProjectSettingsWorkflow::Load(projectFile);
    Check(loaded.succeeded && loaded.projectFileMissing,
        "A missing project file is treated as a first-run project");
    Check(loaded.configuration.name == "Untitled Project" &&
        !loaded.inputSettings.inputMap.GetBindings("MoveLeft").empty(),
        "First-run settings include default project and movement bindings");

    std::string saveError;
    auto configuration = loaded.configuration;
    Check(ember::EditorProjectSettingsWorkflow::SaveInputSettings(
        projectFile, configuration, loaded.inputSettings.inputMap,
        loaded.inputSettings.customActions, &saveError),
        "Default project settings can be persisted");
    loaded = ember::EditorProjectSettingsWorkflow::Load(projectFile);
    Check(loaded.succeeded && !loaded.projectFileMissing &&
        loaded.configuration.name == "Untitled Project",
        "Persisted project settings load without being mistaken for a new project");

    auto saved = ember::EditorProjectSettingsWorkflow::SaveProjectSettings(
        projectFile, loaded.configuration, "Workflow Test",
        "assets", {}, {}, "build/compile_commands.json",
        loaded.inputSettings.inputMap, loaded.inputSettings.customActions);
    Check(saved.succeeded && saved.configuration.name == "Workflow Test" &&
        saved.resolvedAssetDirectory == root / "assets",
        "Project settings save returns the validated configuration and asset root");

    const auto rejected = ember::EditorProjectSettingsWorkflow::SaveProjectSettings(
        projectFile, saved.configuration, "Should Not Save",
        "../outside", {}, {}, {},
        loaded.inputSettings.inputMap, loaded.inputSettings.customActions);
    Check(!rejected.succeeded && !rejected.error.empty(),
        "Unsafe project paths are rejected before writing settings");

    const auto reloaded = ember::EditorProjectSettingsWorkflow::Load(projectFile);
    Check(reloaded.succeeded && reloaded.configuration.name == "Workflow Test",
        "Rejected settings do not overwrite the last valid project file");

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All project settings workflow tests passed.\n";
    return 0;
}
