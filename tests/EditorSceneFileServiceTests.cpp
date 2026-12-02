#include "Editor/EditorSceneFileService.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"

#include <filesystem>
#include <iostream>

namespace
{
int failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\\n';
    }
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember-editor-scene-file-service-tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root / "assets" / "scenes", filesystemError);

    ember::ProjectConfiguration configuration;
    ember::ComponentRegistry registry;
    const auto projectFile = root / "project.emberproject";
    const auto relativeScene = std::filesystem::path("assets/scenes/service-test.emberscene");
    const auto resolved = ember::EditorSceneFileService::ResolvePath(
        projectFile, configuration, relativeScene);
    Check(resolved.has_value(), "ResolvePath accepts a safe project-relative scene path");
    Check(!ember::EditorSceneFileService::ResolvePath(
        projectFile, configuration, std::filesystem::path("../outside.emberscene")),
        "ResolvePath rejects paths that escape the project");

    if (resolved)
    {
        ember::Scene scene("Scene File Service");
        scene.CreateEntity("Persisted Entity");
        std::string error;
        Check(ember::EditorSceneFileService::Save(scene, *resolved, registry, error),
            "Save serializes a Scene to its resolved path");
        auto loaded = ember::EditorSceneFileService::Load(*resolved, registry, error);
        Check(loaded.has_value(), "Load restores a serialized Scene");
        if (loaded)
        {
            Check(loaded->GetName() == "Scene File Service",
                "Load preserves the Scene name");
            Check(loaded->GetEntityCount() == 1,
                "Load preserves Scene entities");
        }
    }

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0)
    {
        std::cerr << failures << " Editor scene file service test(s) failed.\\n";
        return 1;
    }
    std::cout << "All Editor scene file service tests passed.\\n";
    return 0;
}
