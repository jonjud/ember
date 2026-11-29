#include "Editor/EditorThemeFile.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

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
    return std::abs(a.windowPaddingX - b.windowPaddingX) < 0.00001F &&
        std::abs(a.itemSpacingY - b.itemSpacingY) < 0.00001F &&
        std::abs(a.windowRounding - b.windowRounding) < 0.00001F &&
        true;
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
