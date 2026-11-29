#include "Editor/EditorThemePreferences.hpp"

#include "Engine/Core/FileSystem.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <system_error>

namespace ember
{
namespace
{
using Json = nlohmann::json;

bool Fail(std::string* error, const char* message)
{
    if (error != nullptr) *error = message;
    return false;
}
}

bool EditorThemePreferencesStore::Save(const std::filesystem::path& path,
    EditorThemeKind kind, std::string* error)
{
    if (path.empty()) return Fail(error, "Editor preferences path is empty.");

    const char* themeName = nullptr;
    switch (kind)
    {
    case EditorThemeKind::Dark: themeName = "dark"; break;
    case EditorThemeKind::Light: themeName = "light"; break;
    case EditorThemeKind::Custom: themeName = "custom"; break;
    default: return Fail(error, "Unsupported Editor theme.");
    }

    std::error_code filesystemError;
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path(), filesystemError);
    if (filesystemError)
        return Fail(error, "Could not create the Editor preferences directory.");

    try
    {
        const Json document{{"schema_version", 1}, {"theme", themeName}};
        if (!WriteFileAtomically(path, document.dump(2) + "\n", false, error))
            return false;
    }
    catch (const std::exception& exception)
    {
        if (error != nullptr) *error = exception.what();
        return false;
    }

    if (error != nullptr) error->clear();
    return true;
}

std::optional<EditorThemeKind> EditorThemePreferencesStore::Load(
    const std::filesystem::path& path, std::string* error)
{
    try
    {
        std::error_code filesystemError;
        const auto size = std::filesystem::file_size(path, filesystemError);
        if (filesystemError || size > 4096)
        {
            if (error != nullptr) *error = "Editor preferences file is unavailable or too large.";
            return std::nullopt;
        }

        std::ifstream input(path, std::ios::binary);
        if (!input)
        {
            if (error != nullptr) *error = "Could not open the Editor preferences file.";
            return std::nullopt;
        }

        const Json document = Json::parse(input);
        if (!document.is_object() || document.at("schema_version").get<int>() != 1)
        {
            if (error != nullptr) *error = "Unsupported Editor preferences schema.";
            return std::nullopt;
        }

        const std::string theme = document.at("theme").get<std::string>();
        if (theme == "dark")
        {
            if (error != nullptr) error->clear();
            return EditorThemeKind::Dark;
        }
        if (theme == "light")
        {
            if (error != nullptr) error->clear();
            return EditorThemeKind::Light;
        }
        if (theme == "custom")
        {
            if (error != nullptr) error->clear();
            return EditorThemeKind::Custom;
        }

        if (error != nullptr) *error = "Editor preferences contain an unknown theme.";
        return std::nullopt;
    }
    catch (const std::exception& exception)
    {
        if (error != nullptr) *error = exception.what();
        return std::nullopt;
    }
}
} // namespace ember
