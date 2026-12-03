#include "Engine/Project/ProjectExporter.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <system_error>

namespace
{
int failures = 0;

void Check(bool condition, const std::string& message)
{
    if (!condition) { std::cerr << "FAIL: " << message << '\n'; ++failures; }
}

void Write(const std::filesystem::path& path, const std::string& value)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream output(path, std::ios::binary);
    output << value;
}

std::string Read(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
}

int main()
{
    const std::filesystem::path sample = EMBER_TOPDOWN_ARENA_PROJECT_DIR;
    const auto root = std::filesystem::temp_directory_path() / "ember_topdown_arena_export_tests";
    const auto runtimeDirectory = root / "runtime";
    const auto output = root / "export";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);

    Write(runtimeDirectory / "ember_runtime.exe", "runtime fixture");
    Write(runtimeDirectory / "SDL3.dll", "SDL3 fixture");
    Write(runtimeDirectory / "SDL3_image.dll", "SDL3_image fixture");
    Write(runtimeDirectory / "THIRD_PARTY_NOTICES.md", "Third-party notices fixture\n");

    ember::ProjectExportResult result;
    std::string error;
    const bool exported = ember::ProjectExporter::ExportWindows(
        sample / "project.emberproject", runtimeDirectory / "ember_runtime.exe",
        output, &result, &error);
    Check(exported, "Top-down Arena project exports successfully: " + error);

    if (exported)
    {
        Check(std::filesystem::is_regular_file(output / "ember_runtime.exe"), "runtime executable staged");
        Check(std::filesystem::is_regular_file(output / "SDL3.dll"), "SDL3 dependency staged");
        Check(std::filesystem::is_regular_file(output / "SDL3_image.dll"), "SDL3_image dependency staged");
        Check(std::filesystem::is_regular_file(output / "THIRD_PARTY_NOTICES.md"), "notices staged");
        Check(Read(output / "project.emberproject") == Read(sample / "project.emberproject"),
            "project configuration copied unchanged");
        Check(Read(output / "scenes/main.emberscene") == Read(sample / "scenes/main.emberscene"),
            "startup Scene copied unchanged");

        for (const auto* name : {"player", "target", "start_button"})
        {
            const auto relative = std::filesystem::path("assets/scripts") / (std::string(name) + ".lua");
            const auto metadata = std::filesystem::path("assets/scripts") / (std::string(name) + ".lua.emberasset");
            Check(std::filesystem::is_regular_file(output / relative), std::string(name) + " Lua source included");
            Check(std::filesystem::is_regular_file(output / metadata), std::string(name) + " metadata included");
            Check(Read(output / relative) == Read(sample / relative), std::string(name) + " Lua source preserved");
            Check(Read(output / metadata) == Read(sample / metadata), std::string(name) + " metadata preserved");
        }

        try
        {
            std::ifstream stream(output / "ember-export.json", std::ios::binary);
            const auto manifest = nlohmann::json::parse(stream);
            Check(manifest.value("format_version", 0) == 1, "manifest format version is 1");
            Check(manifest.value("platform", std::string{}) == "windows-x64", "manifest platform is Windows x64");
            Check(manifest.value("runtime", std::string{}) == "ember_runtime.exe", "manifest runtime is correct");
            Check(manifest.value("project", std::string{}) == "project.emberproject", "manifest project is correct");
            const auto dependencies = manifest.value("runtime_dependencies", nlohmann::json::array());
            Check(dependencies.is_array() && dependencies.size() == 2, "manifest lists both SDL dependencies");
            Check(std::filesystem::exists(output / manifest.value("startup_scene", std::string{})),
                "manifest startup Scene path exists");
        }
        catch (const std::exception& exception)
        {
            Check(false, std::string("manifest is valid JSON: ") + exception.what());
        }
    }

    std::filesystem::remove_all(root, ec);
    return failures == 0 ? 0 : 1;
}
