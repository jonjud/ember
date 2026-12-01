#include "Editor/EditorStartupSceneService.hpp"

#include "Engine/Scene/ComponentRegistry.hpp"
#include "Engine/Scene/SceneSerializer.hpp"

#include <filesystem>
#include <fstream>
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
        "ember_editor_startup_scene_service_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root, filesystemError);
    if (filesystemError)
    {
        std::cerr << "Could not create test directory: " << filesystemError.message() << '\n';
        return 1;
    }

    const auto scenePath = root / "startup.emberscene";
    const auto invalidPath = root / "invalid.emberscene";
    ember::ComponentRegistry registry;

    ember::Scene source("Startup Scene");
    source.CreateEntity("Player");
    std::string saveError;
    Check(ember::SceneSerializer::Save(source, scenePath, &saveError, &registry),
        "Fixture startup scene is serialized");

    auto loaded = ember::EditorStartupSceneService::Load(scenePath, registry);
    Check(loaded.status == ember::EditorStartupSceneLoadResult::Status::Loaded &&
        loaded.scene.has_value(), "Existing startup scene loads successfully");
    Check(loaded.scene && loaded.scene->GetName() == "Startup Scene" &&
        loaded.scene->GetEntityCount() == 1,
        "Loaded scene preserves its name and entities");

    const auto missing = ember::EditorStartupSceneService::Load(root / "missing.emberscene", registry);
    Check(missing.status == ember::EditorStartupSceneLoadResult::Status::NotFound,
        "Missing startup scene is reported distinctly");

    { std::ofstream out(invalidPath, std::ios::binary); out << "not a valid scene"; }
    const auto invalid = ember::EditorStartupSceneService::Load(invalidPath, registry);
    Check(invalid.status == ember::EditorStartupSceneLoadResult::Status::Failed &&
        !invalid.scene.has_value() && !invalid.error.empty(),
        "Invalid startup scene reports a load failure without returning partial state");

    const auto empty = ember::EditorStartupSceneService::Load({}, registry);
    Check(empty.status == ember::EditorStartupSceneLoadResult::Status::Failed &&
        !empty.error.empty(), "Empty startup scene paths are rejected");

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All startup scene service tests passed.\n";
    return 0;
}
