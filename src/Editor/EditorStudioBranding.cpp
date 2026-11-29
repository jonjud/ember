#include "Editor/EditorStudioBranding.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>
#include <system_error>

namespace ember
{
namespace
{
using Json = nlohmann::json;

std::optional<EditorStudioBranding> Fail(std::string* error, const char* message)
{
    if (error != nullptr) *error = message;
    return std::nullopt;
}
}

std::optional<EditorStudioBranding> EditorStudioBrandingStore::Load(
    const std::filesystem::path& path, std::string* error)
{
    try
    {
        std::error_code filesystemError;
        const auto size = std::filesystem::file_size(path, filesystemError);
        if (path.empty() || filesystemError || size > 4096)
            return Fail(error, "Studio branding file is unavailable or too large.");

        std::ifstream input(path, std::ios::binary);
        if (!input) return Fail(error, "Could not open the studio branding file.");

        const Json document = Json::parse(input);
        if (!document.is_object() ||
            document.at("schema_version").get<int>() != 1)
            return Fail(error, "Unsupported studio branding schema.");

        EditorStudioBranding branding;
        branding.brandName = document.at("brand_name").get<std::string>();
        if (branding.brandName.empty() || branding.brandName.size() > 64)
            return Fail(error, "Studio brand name must contain 1 to 64 bytes.");

        const std::string theme = document.at("default_theme").get<std::string>();
        if (theme == "dark") branding.defaultTheme = EditorThemeKind::Dark;
        else if (theme == "light") branding.defaultTheme = EditorThemeKind::Light;
        else return Fail(error, "Studio default theme must be 'dark' or 'light'.");

        const auto& color = document.at("accent_color");
        if (!color.is_array() || color.size() != 4)
            return Fail(error, "Studio accent_color must contain four channels.");
        float* channels[] = {&branding.accentColor.r, &branding.accentColor.g,
            &branding.accentColor.b, &branding.accentColor.a};
        for (std::size_t index = 0; index < 4; ++index)
        {
            if (!color[index].is_number())
                return Fail(error, "Studio accent channels must be numeric.");
            const double value = color[index].get<double>();
            if (!std::isfinite(value) || value < 0.0 || value > 1.0)
                return Fail(error, "Studio accent channels must be within [0, 1].");
            *channels[index] = static_cast<float>(value);
        }

        if (error != nullptr) error->clear();
        return branding;
    }
    catch (const std::exception& exception)
    {
        if (error != nullptr) *error = exception.what();
        return std::nullopt;
    }
}
} // namespace ember
