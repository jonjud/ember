#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <map>
#include <vector>

namespace ember
{
// Project-level settings stored in a .emberproject file.
// Paths are relative to the directory containing that project file.
struct ProjectConfiguration
{
    static constexpr std::uint32_t CurrentSchemaVersion = 5;

    std::uint32_t schemaVersion = CurrentSchemaVersion;
    std::string name = "Untitled Project";
    std::filesystem::path assetDirectory = "assets";
    std::filesystem::path startupScene;
    // SDL-independent physical key codes, serialized as integer scancodes.
    std::map<std::string, std::vector<std::int32_t>> inputBindings;
    bool inputBindingsConfigured = false;
    // Optional external clangd executable or containing directory. Empty uses discovery defaults.
    std::filesystem::path clangdExecutablePath;
    // Optional path to compile_commands.json, relative to the project file.
    std::filesystem::path compilationDatabasePath;
    // Render dynamic physics bodies between fixed simulation steps.
    bool physicsInterpolationEnabled = true;
};
} // namespace ember
