#include "Editor/EditorProjectSettingsAdapter.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace
{
int g_failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        ++g_failures;
    }
}
}

int main()
{
    using namespace ember;
    const auto projectFile = std::filesystem::temp_directory_path() /
        "ember_editor_project_settings_adapter.emberproject";

    ProjectConfiguration defaults;
    const EditorInputSettings defaultSettings =
        EditorProjectSettingsAdapter::CreateInputSettings(defaults);
    Check(defaultSettings.inputMap.GetBindings("MoveLeft").size() == 2,
        "Unconfigured input settings retain default movement bindings");
    Check(defaultSettings.customActions.empty(),
        "Default input settings have no custom actions");

    ProjectConfiguration configured;
    configured.inputBindingsConfigured = true;
    configured.inputBindings = {
        {"MoveLeft", {SDL_SCANCODE_A, SDL_SCANCODE_LEFT}},
        {"Interact", {SDL_SCANCODE_E}},
        {"Pause", {}},
        {"Invalid", {0, 999}}
    };
    const EditorInputSettings loaded =
        EditorProjectSettingsAdapter::CreateInputSettings(configured);
    Check(loaded.inputMap.GetBindings("MoveLeft").size() == 2,
        "Configured movement bindings are restored");
    Check(loaded.inputMap.GetBindings("Interact").size() == 1,
        "Custom action bindings are restored");
    Check(loaded.inputMap.GetBindings("Pause").empty() &&
        loaded.inputMap.GetAllBindings().contains("Pause"),
        "Custom actions without keys are preserved");
    Check(loaded.inputMap.GetBindings("Invalid").empty(),
        "Invalid persisted scancodes are ignored");
    Check(loaded.customActions.size() == 3,
        "Non-movement actions are exposed as custom actions");

    ProjectConfiguration stored;
    InputMap map = InputMap::CreateDefaultMovementMap();
    Check(map.BindAction("Interact", SDL_SCANCODE_E),
        "Test setup binds custom action");
    Check(map.CreateAction("Pause"), "Test setup creates unbound action");
    EditorProjectSettingsAdapter::StoreInputSettings(stored, map, {"Interact", "Pause"});
    Check(stored.inputBindingsConfigured, "Storing bindings marks them configured");
    Check(stored.inputBindings.at("MoveLeft").size() == 2,
        "Default movement bindings serialize");
    Check(stored.inputBindings.at("Pause").empty(),
        "Empty custom action serializes");
    Check(stored.inputBindings.at("Interact").size() == 1,
        "Custom action binding serializes");

    ProjectConfiguration current;
    current.physicsInterpolationEnabled = false;
    current.inputBindingsConfigured = true;
    current.inputBindings = {{"Jump", {SDL_SCANCODE_SPACE}}};
    std::string error;
    const auto candidate = EditorProjectSettingsAdapter::BuildCandidate(
        current, "Game", "assets", "scenes/start.emberscene", "tools/clangd",
        "build/compile_commands.json", projectFile, &error);
    Check(candidate.has_value() && error.empty(),
        "Safe project settings produce a candidate");
    Check(candidate && candidate->physicsInterpolationEnabled == false,
        "Candidate preserves unrelated configuration fields");
    Check(candidate && candidate->inputBindings == current.inputBindings,
        "Candidate preserves existing input settings");
    Check(!EditorProjectSettingsAdapter::BuildCandidate(current, "", "assets", {},
        {}, {}, projectFile, &error) && !error.empty(),
        "Empty project name is rejected");
    Check(!EditorProjectSettingsAdapter::BuildCandidate(current, "Game", "../outside",
        {}, {}, {}, projectFile, &error),
        "Parent traversal in asset path is rejected");
    Check(!EditorProjectSettingsAdapter::BuildCandidate(current, "Game", "assets",
        "../outside.emberscene", {}, {}, projectFile, &error),
        "Parent traversal in startup scene path is rejected");
    Check(!EditorProjectSettingsAdapter::BuildCandidate(current, "Game", "assets",
        {}, {}, "/absolute/compile_commands.json", projectFile, &error),
        "Absolute compilation database path is rejected");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " editor project settings adapter test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All editor project settings adapter tests passed.\n";
    return EXIT_SUCCESS;
}
