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

Json MetricsToJson(const EditorThemePalette& p)
{
    return Json{
        {"windowRounding", p.windowRounding}, {"childRounding", p.childRounding},
        {"frameRounding", p.frameRounding}, {"popupRounding", p.popupRounding},
        {"scrollbarRounding", p.scrollbarRounding}, {"grabRounding", p.grabRounding},
        {"windowBorderSize", p.windowBorderSize}, {"frameBorderSize", p.frameBorderSize},
        {"popupBorderSize", p.popupBorderSize}, {"windowPaddingX", p.windowPaddingX},
        {"windowPaddingY", p.windowPaddingY}, {"framePaddingX", p.framePaddingX},
        {"framePaddingY", p.framePaddingY}, {"itemSpacingX", p.itemSpacingX},
        {"itemSpacingY", p.itemSpacingY}, {"itemInnerSpacingX", p.itemInnerSpacingX},
        {"itemInnerSpacingY", p.itemInnerSpacingY}, {"indentSpacing", p.indentSpacing},
        {"scrollbarSize", p.scrollbarSize}, {"grabMinSize", p.grabMinSize}
    };
}

bool ReadMetrics(const Json& value, EditorThemePalette& p)
{
    if (!value.is_object()) return false;
    const auto read = [&value](const char* key, float& output)
    {
        if (!value.contains(key) || !value.at(key).is_number()) return false;
        const double number = value.at(key).get<double>();
        if (!std::isfinite(number) || number < 0.0 || number > 128.0) return false;
        output = static_cast<float>(number);
        return true;
    };
    return read("windowRounding", p.windowRounding) &&
        read("childRounding", p.childRounding) && read("frameRounding", p.frameRounding) &&
        read("popupRounding", p.popupRounding) && read("scrollbarRounding", p.scrollbarRounding) &&
        read("grabRounding", p.grabRounding) && read("windowBorderSize", p.windowBorderSize) &&
        read("frameBorderSize", p.frameBorderSize) && read("popupBorderSize", p.popupBorderSize) &&
        read("windowPaddingX", p.windowPaddingX) && read("windowPaddingY", p.windowPaddingY) &&
        read("framePaddingX", p.framePaddingX) && read("framePaddingY", p.framePaddingY) &&
        read("itemSpacingX", p.itemSpacingX) && read("itemSpacingY", p.itemSpacingY) &&
        read("itemInnerSpacingX", p.itemInnerSpacingX) && read("itemInnerSpacingY", p.itemInnerSpacingY) &&
        read("indentSpacing", p.indentSpacing) && read("scrollbarSize", p.scrollbarSize) &&
        read("grabMinSize", p.grabMinSize);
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
    result["viewportGrid"] = ColorToJson(palette.viewportGrid);
    result["viewportAxis"] = ColorToJson(palette.viewportAxis);
    result["missingTexture"] = ColorToJson(palette.missingTexture);
    result["entityOutline"] = ColorToJson(palette.entityOutline);
    result["entitySelected"] = ColorToJson(palette.entitySelected);
    result["entitySelectedLabel"] = ColorToJson(palette.entitySelectedLabel);
    result["uiCanvasOutline"] = ColorToJson(palette.uiCanvasOutline);
    result["uiPanelOutline"] = ColorToJson(palette.uiPanelOutline);
    result["uiButtonDisabledOutline"] = ColorToJson(palette.uiButtonDisabledOutline);
    result["uiButtonPressedOutline"] = ColorToJson(palette.uiButtonPressedOutline);
    result["uiButtonHoveredOutline"] = ColorToJson(palette.uiButtonHoveredOutline);
    result["uiButtonOutline"] = ColorToJson(palette.uiButtonOutline);
    result["uiButtonText"] = ColorToJson(palette.uiButtonText);
    result["physicsSensor"] = ColorToJson(palette.physicsSensor);
    result["physicsSolid"] = ColorToJson(palette.physicsSolid);
    result["gizmoRotate"] = ColorToJson(palette.gizmoRotate);
    result["gizmoRotateHandle"] = ColorToJson(palette.gizmoRotateHandle);
    result["gizmoRotateLabel"] = ColorToJson(palette.gizmoRotateLabel);
    result["gizmoMoveX"] = ColorToJson(palette.gizmoMoveX);
    result["gizmoMoveY"] = ColorToJson(palette.gizmoMoveY);
    result["gizmoScaleX"] = ColorToJson(palette.gizmoScaleX);
    result["gizmoScaleY"] = ColorToJson(palette.gizmoScaleY);
    result["gizmoPivot"] = ColorToJson(palette.gizmoPivot);
    result["scriptDiagnostic"] = ColorToJson(palette.scriptDiagnostic);
    return result;
}

bool ReadPalette(const Json& value, EditorThemePalette& palette)
{
    if (!value.is_object()) return false;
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
    if (value.contains("viewportGrid") && !ReadColor(value.at("viewportGrid"), palette.viewportGrid)) return false;
    if (value.contains("viewportAxis") && !ReadColor(value.at("viewportAxis"), palette.viewportAxis)) return false;
    if (value.contains("missingTexture") && !ReadColor(value.at("missingTexture"), palette.missingTexture)) return false;
    if (value.contains("entityOutline") && !ReadColor(value.at("entityOutline"), palette.entityOutline)) return false;
    if (value.contains("entitySelected") && !ReadColor(value.at("entitySelected"), palette.entitySelected)) return false;
    if (value.contains("entitySelectedLabel") && !ReadColor(value.at("entitySelectedLabel"), palette.entitySelectedLabel)) return false;
    if (value.contains("uiCanvasOutline") && !ReadColor(value.at("uiCanvasOutline"), palette.uiCanvasOutline)) return false;
    if (value.contains("uiPanelOutline") && !ReadColor(value.at("uiPanelOutline"), palette.uiPanelOutline)) return false;
    if (value.contains("uiButtonDisabledOutline") && !ReadColor(value.at("uiButtonDisabledOutline"), palette.uiButtonDisabledOutline)) return false;
    if (value.contains("uiButtonPressedOutline") && !ReadColor(value.at("uiButtonPressedOutline"), palette.uiButtonPressedOutline)) return false;
    if (value.contains("uiButtonHoveredOutline") && !ReadColor(value.at("uiButtonHoveredOutline"), palette.uiButtonHoveredOutline)) return false;
    if (value.contains("uiButtonOutline") && !ReadColor(value.at("uiButtonOutline"), palette.uiButtonOutline)) return false;
    if (value.contains("uiButtonText") && !ReadColor(value.at("uiButtonText"), palette.uiButtonText)) return false;
    if (value.contains("physicsSensor") && !ReadColor(value.at("physicsSensor"), palette.physicsSensor)) return false;
    if (value.contains("physicsSolid") && !ReadColor(value.at("physicsSolid"), palette.physicsSolid)) return false;
    if (value.contains("gizmoRotate") && !ReadColor(value.at("gizmoRotate"), palette.gizmoRotate)) return false;
    if (value.contains("gizmoRotateHandle") && !ReadColor(value.at("gizmoRotateHandle"), palette.gizmoRotateHandle)) return false;
    if (value.contains("gizmoRotateLabel") && !ReadColor(value.at("gizmoRotateLabel"), palette.gizmoRotateLabel)) return false;
    if (value.contains("gizmoMoveX") && !ReadColor(value.at("gizmoMoveX"), palette.gizmoMoveX)) return false;
    if (value.contains("gizmoMoveY") && !ReadColor(value.at("gizmoMoveY"), palette.gizmoMoveY)) return false;
    if (value.contains("gizmoScaleX") && !ReadColor(value.at("gizmoScaleX"), palette.gizmoScaleX)) return false;
    if (value.contains("gizmoScaleY") && !ReadColor(value.at("gizmoScaleY"), palette.gizmoScaleY)) return false;
    if (value.contains("gizmoPivot") && !ReadColor(value.at("gizmoPivot"), palette.gizmoPivot)) return false;
    if (value.contains("scriptDiagnostic") && !ReadColor(value.at("scriptDiagnostic"), palette.scriptDiagnostic)) return false;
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
            {"colors", PaletteToJson(palette)}, {"metrics", MetricsToJson(palette)}};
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
        const Json& colorData = document.at("colors");
        const bool legacyLightPalette = colorData.is_object() &&
            colorData.contains("canvasBackground") &&
            colorData.at("canvasBackground").is_array() &&
            !colorData.at("canvasBackground").empty() &&
            colorData.at("canvasBackground")[0].is_number() &&
            colorData.at("canvasBackground")[0].get<double>() > 0.5;
        result.palette = GetEditorThemePalette(
            legacyLightPalette ? EditorThemeKind::Light : EditorThemeKind::Dark);
        result.name = document.at("name").get<std::string>();
        if (result.name.empty() || result.name.size() > 64 ||
            !ReadPalette(document.at("colors"), result.palette) ||
            (document.contains("metrics") && !ReadMetrics(document.at("metrics"), result.palette)))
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
