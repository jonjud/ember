#include "Editor/EditorThemeFile.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <nlohmann/json.hpp>

namespace
{
int g_failures = 0;
void Check(bool condition, const char* description)
{
    if (!condition) { std::cerr << "[FAIL] " << description << '\n'; ++g_failures; }
    else std::cout << "[PASS] " << description << '\n';
}
bool SameColor(const ember::EditorColor& a, const ember::EditorColor& b)
{
    return std::abs(a.r-b.r)<0.00001F && std::abs(a.g-b.g)<0.00001F &&
        std::abs(a.b-b.b)<0.00001F && std::abs(a.a-b.a)<0.00001F;
}
bool SamePalette(const ember::EditorThemePalette& a, const ember::EditorThemePalette& b)
{
    if (!SameColor(a.text, b.text)) return false;
    if (!SameColor(a.textDisabled, b.textDisabled)) return false;
    if (!SameColor(a.windowBg, b.windowBg)) return false;
    if (!SameColor(a.childBg, b.childBg)) return false;
    if (!SameColor(a.popupBg, b.popupBg)) return false;
    if (!SameColor(a.border, b.border)) return false;
    if (!SameColor(a.frameBg, b.frameBg)) return false;
    if (!SameColor(a.frameHovered, b.frameHovered)) return false;
    if (!SameColor(a.frameActive, b.frameActive)) return false;
    if (!SameColor(a.titleBg, b.titleBg)) return false;
    if (!SameColor(a.titleActive, b.titleActive)) return false;
    if (!SameColor(a.menuBarBg, b.menuBarBg)) return false;
    if (!SameColor(a.scrollbarBg, b.scrollbarBg)) return false;
    if (!SameColor(a.scrollbarGrab, b.scrollbarGrab)) return false;
    if (!SameColor(a.scrollbarGrabHovered, b.scrollbarGrabHovered)) return false;
    if (!SameColor(a.scrollbarGrabActive, b.scrollbarGrabActive)) return false;
    if (!SameColor(a.checkMark, b.checkMark)) return false;
    if (!SameColor(a.sliderGrab, b.sliderGrab)) return false;
    if (!SameColor(a.sliderGrabActive, b.sliderGrabActive)) return false;
    if (!SameColor(a.button, b.button)) return false;
    if (!SameColor(a.buttonHovered, b.buttonHovered)) return false;
    if (!SameColor(a.buttonActive, b.buttonActive)) return false;
    if (!SameColor(a.header, b.header)) return false;
    if (!SameColor(a.headerHovered, b.headerHovered)) return false;
    if (!SameColor(a.headerActive, b.headerActive)) return false;
    if (!SameColor(a.separator, b.separator)) return false;
    if (!SameColor(a.resizeGrip, b.resizeGrip)) return false;
    if (!SameColor(a.tab, b.tab)) return false;
    if (!SameColor(a.tabHovered, b.tabHovered)) return false;
    if (!SameColor(a.tabActive, b.tabActive)) return false;
    if (!SameColor(a.selection, b.selection)) return false;
    if (!SameColor(a.accent, b.accent)) return false;
    if (!SameColor(a.canvasBackground, b.canvasBackground)) return false;
    if (!SameColor(a.warning, b.warning)) return false;
    if (!SameColor(a.error, b.error)) return false;
    if (!SameColor(a.success, b.success)) return false;
    if (!SameColor(a.info, b.info)) return false;
    if (!SameColor(a.logDebug, b.logDebug)) return false;
    if (!SameColor(a.viewportGrid, b.viewportGrid)) return false;
    if (!SameColor(a.viewportAxis, b.viewportAxis)) return false;
    if (!SameColor(a.missingTexture, b.missingTexture)) return false;
    if (!SameColor(a.entityOutline, b.entityOutline)) return false;
    if (!SameColor(a.entitySelected, b.entitySelected)) return false;
    if (!SameColor(a.entitySelectedLabel, b.entitySelectedLabel)) return false;
    if (!SameColor(a.uiCanvasOutline, b.uiCanvasOutline)) return false;
    if (!SameColor(a.uiPanelOutline, b.uiPanelOutline)) return false;
    if (!SameColor(a.uiButtonDisabledOutline, b.uiButtonDisabledOutline)) return false;
    if (!SameColor(a.uiButtonPressedOutline, b.uiButtonPressedOutline)) return false;
    if (!SameColor(a.uiButtonHoveredOutline, b.uiButtonHoveredOutline)) return false;
    if (!SameColor(a.uiButtonOutline, b.uiButtonOutline)) return false;
    if (!SameColor(a.uiButtonText, b.uiButtonText)) return false;
    if (!SameColor(a.physicsSensor, b.physicsSensor)) return false;
    if (!SameColor(a.physicsSolid, b.physicsSolid)) return false;
    if (!SameColor(a.gizmoRotate, b.gizmoRotate)) return false;
    if (!SameColor(a.gizmoRotateHandle, b.gizmoRotateHandle)) return false;
    if (!SameColor(a.gizmoRotateLabel, b.gizmoRotateLabel)) return false;
    if (!SameColor(a.gizmoMoveX, b.gizmoMoveX)) return false;
    if (!SameColor(a.gizmoMoveY, b.gizmoMoveY)) return false;
    if (!SameColor(a.gizmoScaleX, b.gizmoScaleX)) return false;
    if (!SameColor(a.gizmoScaleY, b.gizmoScaleY)) return false;
    if (!SameColor(a.gizmoPivot, b.gizmoPivot)) return false;
    if (!SameColor(a.scriptDiagnostic, b.scriptDiagnostic)) return false;
    const float* metricsA[] = {&a.windowRounding, &a.childRounding, &a.frameRounding,
        &a.popupRounding, &a.scrollbarRounding, &a.grabRounding, &a.windowBorderSize,
        &a.frameBorderSize, &a.popupBorderSize, &a.windowPaddingX, &a.windowPaddingY,
        &a.framePaddingX, &a.framePaddingY, &a.itemSpacingX, &a.itemSpacingY,
        &a.itemInnerSpacingX, &a.itemInnerSpacingY, &a.indentSpacing, &a.scrollbarSize,
        &a.grabMinSize};
    const float* metricsB[] = {&b.windowRounding, &b.childRounding, &b.frameRounding,
        &b.popupRounding, &b.scrollbarRounding, &b.grabRounding, &b.windowBorderSize,
        &b.frameBorderSize, &b.popupBorderSize, &b.windowPaddingX, &b.windowPaddingY,
        &b.framePaddingX, &b.framePaddingY, &b.itemSpacingX, &b.itemSpacingY,
        &b.itemInnerSpacingX, &b.itemInnerSpacingY, &b.indentSpacing, &b.scrollbarSize,
        &b.grabMinSize};
    for (std::size_t i = 0; i < std::size(metricsA); ++i)
        if (std::abs(*metricsA[i] - *metricsB[i]) >= 0.00001F) return false;
    return true;
}
}
int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember_theme_file_tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    const auto path = root / "custom.embertheme";
    std::string error;
    const auto palette = ember::GetEditorThemePalette(ember::EditorThemeKind::Light);
    Check(ember::EditorThemeFileStore::Save(path, "Studio Light", palette, &error),
        "Theme file exports successfully");
    auto loaded = ember::EditorThemeFileStore::Load(path, &error);
    Check(loaded.has_value(), "Exported theme imports successfully");
    Check(loaded && loaded->name == "Studio Light", "Theme name round-trips");
    Check(loaded && SamePalette(loaded->palette, palette), "All theme colors and spacing metrics round-trip");
    if (loaded) Check(std::abs(loaded->palette.windowPaddingX - palette.windowPaddingX) < 0.00001F,
        "Window padding metric round-trips");

    {
        std::ifstream exported(path);
        nlohmann::json legacy = nlohmann::json::parse(exported);
        for (const char* key : {"viewportGrid", "viewportAxis", "missingTexture",
            "entityOutline", "entitySelected", "entitySelectedLabel", "uiCanvasOutline",
            "uiPanelOutline", "uiButtonDisabledOutline", "uiButtonPressedOutline",
            "uiButtonHoveredOutline", "uiButtonOutline", "uiButtonText", "physicsSensor",
            "physicsSolid", "gizmoRotate", "gizmoRotateHandle", "gizmoRotateLabel",
            "gizmoMoveX", "gizmoMoveY", "gizmoScaleX", "gizmoScaleY", "gizmoPivot",
            "scriptDiagnostic"})
            legacy["colors"].erase(key);
        legacy.erase("metrics");
        std::ofstream(path, std::ios::trunc) << legacy.dump(2);
        auto legacyTheme = ember::EditorThemeFileStore::Load(path, &error);
        Check(legacyTheme.has_value(), "Legacy theme files without new colors or spacing remain importable");
        Check(legacyTheme && std::abs(legacyTheme->palette.windowPaddingX - 8.0F) < 0.00001F,
            "Legacy theme files receive safe default spacing metrics");
    }

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":99,"name":"Bad","colors":{}})";
    Check(!ember::EditorThemeFileStore::Load(path, &error),
        "Unsupported schema is rejected");
    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"name":"Bad","colors":{"text":[0,0,0,1]}})";
    Check(!ember::EditorThemeFileStore::Load(path, &error),
        "Incomplete palette is rejected");
    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"name":"Bad","colors":{"text":[0,0,0,2]}})";
    Check(!ember::EditorThemeFileStore::Load(path, &error),
        "Out-of-range color channels are rejected");
    std::ofstream(path, std::ios::trunc) << "{ invalid";
    Check(!ember::EditorThemeFileStore::Load(path, &error),
        "Malformed theme JSON is rejected");
    Check(!ember::EditorThemeFileStore::Save(path, "", palette, &error),
        "Empty theme names are rejected");
    std::filesystem::remove_all(root, ec);
    if (g_failures != 0) return 1;
    std::cout << "All theme file tests passed.\n";
    return 0;
}
