#include "Editor/EditorTheme.hpp"

#include <array>
#include <cmath>
#include <iostream>

namespace
{
int failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\n';
    }
}

float Linearize(float value)
{
    return value <= 0.04045F
        ? value / 12.92F
        : std::pow((value + 0.055F) / 1.055F, 2.4F);
}

float Luminance(const ember::EditorColor& color)
{
    return 0.2126F * Linearize(color.r) +
        0.7152F * Linearize(color.g) +
        0.0722F * Linearize(color.b);
}

float ContrastRatio(const ember::EditorColor& a, const ember::EditorColor& b)
{
    const float first = Luminance(a);
    const float second = Luminance(b);
    const float lighter = first > second ? first : second;
    const float darker = first > second ? second : first;
    return (lighter + 0.05F) / (darker + 0.05F);
}

bool IsValid(const ember::EditorColor& color)
{
    return color.r >= 0.0F && color.r <= 1.0F &&
        color.g >= 0.0F && color.g <= 1.0F &&
        color.b >= 0.0F && color.b <= 1.0F &&
        color.a >= 0.0F && color.a <= 1.0F;
}

bool ValidateMetrics(const ember::EditorThemePalette& p)
{
    const float values[] = {p.windowRounding, p.childRounding, p.frameRounding,
        p.popupRounding, p.scrollbarRounding, p.grabRounding, p.windowBorderSize,
        p.frameBorderSize, p.popupBorderSize, p.windowPaddingX, p.windowPaddingY,
        p.framePaddingX, p.framePaddingY, p.itemSpacingX, p.itemSpacingY,
        p.itemInnerSpacingX, p.itemInnerSpacingY, p.indentSpacing, p.scrollbarSize,
        p.grabMinSize};
    for (float value : values)
        if (!std::isfinite(value) || value < 0.0F || value > 128.0F) return false;
    return true;
}

bool ValidatePalette(const ember::EditorThemePalette& p)
{
    const std::array colors{
        p.text, p.textDisabled, p.windowBg, p.childBg, p.popupBg, p.border,
        p.frameBg, p.frameHovered, p.frameActive, p.titleBg, p.titleActive,
        p.menuBarBg, p.scrollbarBg, p.scrollbarGrab, p.scrollbarGrabHovered,
        p.scrollbarGrabActive, p.checkMark, p.sliderGrab, p.sliderGrabActive,
        p.button, p.buttonHovered, p.buttonActive, p.header, p.headerHovered,
        p.headerActive, p.separator, p.resizeGrip, p.tab, p.tabHovered,
        p.tabActive, p.selection, p.accent, p.canvasBackground, p.warning,
        p.error, p.success, p.info, p.logDebug,
        p.viewportGrid, p.viewportAxis, p.missingTexture, p.entityOutline,
        p.entitySelected, p.entitySelectedLabel, p.uiCanvasOutline, p.uiPanelOutline,
        p.uiButtonDisabledOutline, p.uiButtonPressedOutline, p.uiButtonHoveredOutline,
        p.uiButtonOutline, p.uiButtonText, p.physicsSensor, p.physicsSolid,
        p.gizmoRotate, p.gizmoRotateHandle, p.gizmoRotateLabel, p.gizmoMoveX,
        p.gizmoMoveY, p.gizmoScaleX, p.gizmoScaleY, p.gizmoPivot, p.scriptDiagnostic
    };
    for (const auto& color : colors)
        if (!IsValid(color)) return false;
    return ContrastRatio(p.text, p.windowBg) >= 4.5F &&
        ContrastRatio(p.text, p.childBg) >= 4.5F;
}
}

int main()
{
    const auto dark = ember::GetEditorThemePalette(ember::EditorThemeKind::Dark);
    const auto light = ember::GetEditorThemePalette(ember::EditorThemeKind::Light);

    Check(ValidatePalette(dark), "Dark palette colors are normalized and text contrast is readable");
    Check(ValidatePalette(light), "Light palette colors are normalized and text contrast is readable");
    Check(ValidateMetrics(dark) && ValidateMetrics(light),
        "Dark and Light theme spacing/rounding metrics are finite and bounded");
    Check(dark.windowBg.r < dark.text.r, "Dark theme uses a dark surface and light text");
    Check(light.windowBg.r > light.text.r, "Light theme uses a light surface and dark text");
    Check(dark.accent.r != light.accent.r ||
        dark.accent.g != light.accent.g ||
        dark.accent.b != light.accent.b, "Dark and light themes define distinct accents");
    Check(dark.warning.r > dark.warning.g, "Dark theme warning token is distinct and warm");
    Check(light.error.r > light.error.g, "Light theme error token is distinct and red");
    Check(dark.success.g > dark.success.r, "Dark theme success token is distinct and green");

    if (failures != 0)
    {
        std::cerr << failures << " editor theme test(s) failed.\n";
        return 1;
    }
    std::cout << "Editor theme palette tests passed.\n";
    return 0;
}
