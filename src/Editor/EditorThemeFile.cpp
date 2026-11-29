#include "Editor/EditorThemeFile.hpp"

#include "Engine/Core/FileSystem.hpp"

#include <nlohmann/json.hpp>

#include <cmath>
#include <fstream>

namespace ember
{
namespace
{
using Json = nlohmann::json;

Json ColorToJson(const EditorColor& color)
{
    return Json::array({color.r, color.g, color.b, color.a});
}

bool ReadColor(const Json& value, EditorColor& color)
{
    if (!value.is_array() || value.size() != 4) return false;
    float* channels[] = {&color.r, &color.g, &color.b, &color.a};
    for (std::size_t i = 0; i < 4; ++i)
    {
        if (!value[i].is_number()) return false;
        const double channel = value[i].get<double>();
        if (!std::isfinite(channel) || channel < 0.0 || channel > 1.0) return false;
        *channels[i] = static_cast<float>(channel);
    }
    return true;
}

bool Fail(std::string* error, const char* message)
{
    if (error != nullptr) *error = message;
    return false;
}

Json PaletteToJson(const EditorThemePalette& palette)
{
    Json result = Json::object();
    result["text"] = ColorToJson(palette.text);
    result["textDisabled"] = ColorToJson(palette.textDisabled);
    result["windowBg"] = ColorToJson(palette.windowBg);
    result["childBg"] = ColorToJson(palette.childBg);
    result["popupBg"] = ColorToJson(palette.popupBg);
    result["border"] = ColorToJson(palette.border);
    result["frameBg"] = ColorToJson(palette.frameBg);
    result["frameHovered"] = ColorToJson(palette.frameHovered);
    result["frameActive"] = ColorToJson(palette.frameActive);
    result["titleBg"] = ColorToJson(palette.titleBg);
    result["titleActive"] = ColorToJson(palette.titleActive);
    result["menuBarBg"] = ColorToJson(palette.menuBarBg);
    result["scrollbarBg"] = ColorToJson(palette.scrollbarBg);
    result["scrollbarGrab"] = ColorToJson(palette.scrollbarGrab);
    result["scrollbarGrabHovered"] = ColorToJson(palette.scrollbarGrabHovered);
    result["scrollbarGrabActive"] = ColorToJson(palette.scrollbarGrabActive);
    result["checkMark"] = ColorToJson(palette.checkMark);
    result["sliderGrab"] = ColorToJson(palette.sliderGrab);
    result["sliderGrabActive"] = ColorToJson(palette.sliderGrabActive);
    result["button"] = ColorToJson(palette.button);
    result["buttonHovered"] = ColorToJson(palette.buttonHovered);
    result["buttonActive"] = ColorToJson(palette.buttonActive);
    result["header"] = ColorToJson(palette.header);
    result["headerHovered"] = ColorToJson(palette.headerHovered);
    result["headerActive"] = ColorToJson(palette.headerActive);
    result["separator"] = ColorToJson(palette.separator);
    result["resizeGrip"] = ColorToJson(palette.resizeGrip);
    result["tab"] = ColorToJson(palette.tab);
    result["tabHovered"] = ColorToJson(palette.tabHovered);
    result["tabActive"] = ColorToJson(palette.tabActive);
    result["selection"] = ColorToJson(palette.selection);
    result["accent"] = ColorToJson(palette.accent);
    result["canvasBackground"] = ColorToJson(palette.canvasBackground);
    result["warning"] = ColorToJson(palette.warning);
    result["error"] = ColorToJson(palette.error);
    result["success"] = ColorToJson(palette.success);
    result["info"] = ColorToJson(palette.info);
    result["logDebug"] = ColorToJson(palette.logDebug);
    return result;
}

bool ReadPalette(const Json& value, EditorThemePalette& palette)
{
    if (!value.is_object() || value.size() != 38) return false;
    if (!value.contains("text") || !ReadColor(value.at("text"), palette.text)) return false;
    if (!value.contains("textDisabled") || !ReadColor(value.at("textDisabled"), palette.textDisabled)) return false;
    if (!value.contains("windowBg") || !ReadColor(value.at("windowBg"), palette.windowBg)) return false;
    if (!value.contains("childBg") || !ReadColor(value.at("childBg"), palette.childBg)) return false;
    if (!value.contains("popupBg") || !ReadColor(value.at("popupBg"), palette.popupBg)) return false;
    if (!value.contains("border") || !ReadColor(value.at("border"), palette.border)) return false;
    if (!value.contains("frameBg") || !ReadColor(value.at("frameBg"), palette.frameBg)) return false;
    if (!value.contains("frameHovered") || !ReadColor(value.at("frameHovered"), palette.frameHovered)) return false;
    if (!value.contains("frameActive") || !ReadColor(value.at("frameActive"), palette.frameActive)) return false;
    if (!value.contains("titleBg") || !ReadColor(value.at("titleBg"), palette.titleBg)) return false;
    if (!value.contains("titleActive") || !ReadColor(value.at("titleActive"), palette.titleActive)) return false;
    if (!value.contains("menuBarBg") || !ReadColor(value.at("menuBarBg"), palette.menuBarBg)) return false;
    if (!value.contains("scrollbarBg") || !ReadColor(value.at("scrollbarBg"), palette.scrollbarBg)) return false;
    if (!value.contains("scrollbarGrab") || !ReadColor(value.at("scrollbarGrab"), palette.scrollbarGrab)) return false;
    if (!value.contains("scrollbarGrabHovered") || !ReadColor(value.at("scrollbarGrabHovered"), palette.scrollbarGrabHovered)) return false;
    if (!value.contains("scrollbarGrabActive") || !ReadColor(value.at("scrollbarGrabActive"), palette.scrollbarGrabActive)) return false;
    if (!value.contains("checkMark") || !ReadColor(value.at("checkMark"), palette.checkMark)) return false;
    if (!value.contains("sliderGrab") || !ReadColor(value.at("sliderGrab"), palette.sliderGrab)) return false;
    if (!value.contains("sliderGrabActive") || !ReadColor(value.at("sliderGrabActive"), palette.sliderGrabActive)) return false;
    if (!value.contains("button") || !ReadColor(value.at("button"), palette.button)) return false;
    if (!value.contains("buttonHovered") || !ReadColor(value.at("buttonHovered"), palette.buttonHovered)) return false;
    if (!value.contains("buttonActive") || !ReadColor(value.at("buttonActive"), palette.buttonActive)) return false;
    if (!value.contains("header") || !ReadColor(value.at("header"), palette.header)) return false;
    if (!value.contains("headerHovered") || !ReadColor(value.at("headerHovered"), palette.headerHovered)) return false;
    if (!value.contains("headerActive") || !ReadColor(value.at("headerActive"), palette.headerActive)) return false;
    if (!value.contains("separator") || !ReadColor(value.at("separator"), palette.separator)) return false;
    if (!value.contains("resizeGrip") || !ReadColor(value.at("resizeGrip"), palette.resizeGrip)) return false;
    if (!value.contains("tab") || !ReadColor(value.at("tab"), palette.tab)) return false;
    if (!value.contains("tabHovered") || !ReadColor(value.at("tabHovered"), palette.tabHovered)) return false;
    if (!value.contains("tabActive") || !ReadColor(value.at("tabActive"), palette.tabActive)) return false;
    if (!value.contains("selection") || !ReadColor(value.at("selection"), palette.selection)) return false;
    if (!value.contains("accent") || !ReadColor(value.at("accent"), palette.accent)) return false;
    if (!value.contains("canvasBackground") || !ReadColor(value.at("canvasBackground"), palette.canvasBackground)) return false;
    if (!value.contains("warning") || !ReadColor(value.at("warning"), palette.warning)) return false;
    if (!value.contains("error") || !ReadColor(value.at("error"), palette.error)) return false;
    if (!value.contains("success") || !ReadColor(value.at("success"), palette.success)) return false;
    if (!value.contains("info") || !ReadColor(value.at("info"), palette.info)) return false;
    if (!value.contains("logDebug") || !ReadColor(value.at("logDebug"), palette.logDebug)) return false;
    return true;
}
} // namespace

bool EditorThemeFileStore::Save(const std::filesystem::path& path,
    std::string_view name, const EditorThemePalette& palette, std::string* error)
{
    if (path.empty()) return Fail(error, "Theme file path is empty.");
    if (name.empty() || name.size() > 64)
        return Fail(error, "Theme name must contain 1 to 64 bytes.");
    try
    {
        const Json document{{"schema_version", 1}, {"name", name},
            {"colors", PaletteToJson(palette)}};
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

std::optional<EditorThemeFile> EditorThemeFileStore::Load(
    const std::filesystem::path& path, std::string* error)
{
    try
    {
        std::error_code filesystemError;
        const auto size = std::filesystem::file_size(path, filesystemError);
        if (filesystemError || size > 65536)
        {
            if (error != nullptr) *error = "Theme file is unavailable or exceeds 64 KiB.";
            return std::nullopt;
        }
        std::ifstream input(path, std::ios::binary);
        if (!input)
        {
            if (error != nullptr) *error = "Could not open theme file.";
            return std::nullopt;
        }
        const Json document = Json::parse(input);
        if (!document.is_object() || document.at("schema_version").get<int>() != 1)
        {
            if (error != nullptr) *error = "Unsupported theme file schema.";
            return std::nullopt;
        }
        if (!document.at("name").is_string())
        {
            if (error != nullptr) *error = "Theme name must be a string.";
            return std::nullopt;
        }
        EditorThemeFile result;
        result.name = document.at("name").get<std::string>();
        if (result.name.empty() || result.name.size() > 64 ||
            !ReadPalette(document.at("colors"), result.palette))
        {
            if (error != nullptr) *error = "Theme file contains invalid or incomplete palette data.";
            return std::nullopt;
        }
        if (error != nullptr) error->clear();
        return result;
    }
    catch (const std::exception& exception)
    {
        if (error != nullptr) *error = exception.what();
        return std::nullopt;
    }
}
} // namespace ember
