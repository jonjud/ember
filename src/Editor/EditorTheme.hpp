#pragma once

namespace ember
{
enum class EditorThemeKind
{
    Dark,
    Light,
    Custom
};

struct EditorColor
{
    float r = 0.0F;
    float g = 0.0F;
    float b = 0.0F;
    float a = 1.0F;
};

struct EditorThemePalette
{
    EditorColor text;
    EditorColor textDisabled;
    EditorColor windowBg;
    EditorColor childBg;
    EditorColor popupBg;
    EditorColor border;
    EditorColor frameBg;
    EditorColor frameHovered;
    EditorColor frameActive;
    EditorColor titleBg;
    EditorColor titleActive;
    EditorColor menuBarBg;
    EditorColor scrollbarBg;
    EditorColor scrollbarGrab;
    EditorColor scrollbarGrabHovered;
    EditorColor scrollbarGrabActive;
    EditorColor checkMark;
    EditorColor sliderGrab;
    EditorColor sliderGrabActive;
    EditorColor button;
    EditorColor buttonHovered;
    EditorColor buttonActive;
    EditorColor header;
    EditorColor headerHovered;
    EditorColor headerActive;
    EditorColor separator;
    EditorColor resizeGrip;
    EditorColor tab;
    EditorColor tabHovered;
    EditorColor tabActive;
    EditorColor selection;
    EditorColor accent;
    EditorColor canvasBackground;
    EditorColor warning;
    EditorColor error;
    EditorColor success;
    EditorColor info;
    EditorColor logDebug;
    EditorColor viewportGrid;
    EditorColor viewportAxis;
    EditorColor missingTexture;
    EditorColor entityOutline;
    EditorColor entitySelected;
    EditorColor entitySelectedLabel;
    EditorColor uiCanvasOutline;
    EditorColor uiPanelOutline;
    EditorColor uiButtonDisabledOutline;
    EditorColor uiButtonPressedOutline;
    EditorColor uiButtonHoveredOutline;
    EditorColor uiButtonOutline;
    EditorColor uiButtonText;
    EditorColor physicsSensor;
    EditorColor physicsSolid;
    EditorColor gizmoRotate;
    EditorColor gizmoRotateHandle;
    EditorColor gizmoRotateLabel;
    EditorColor gizmoMoveX;
    EditorColor gizmoMoveY;
    EditorColor gizmoScaleX;
    EditorColor gizmoScaleY;
    EditorColor gizmoPivot;
    EditorColor scriptDiagnostic;

    float windowRounding = 6.0F;
    float childRounding = 5.0F;
    float frameRounding = 4.0F;
    float popupRounding = 5.0F;
    float scrollbarRounding = 6.0F;
    float grabRounding = 4.0F;
    float windowBorderSize = 1.0F;
    float frameBorderSize = 0.0F;
    float popupBorderSize = 1.0F;
    float windowPaddingX = 8.0F;
    float windowPaddingY = 8.0F;
    float framePaddingX = 5.0F;
    float framePaddingY = 3.0F;
    float itemSpacingX = 8.0F;
    float itemSpacingY = 4.0F;
    float itemInnerSpacingX = 4.0F;
    float itemInnerSpacingY = 4.0F;
    float indentSpacing = 21.0F;
    float scrollbarSize = 14.0F;
    float grabMinSize = 10.0F;
};

[[nodiscard]] constexpr EditorThemePalette GetEditorThemePalette(EditorThemeKind kind)
{
    EditorThemePalette palette{};
    if (kind == EditorThemeKind::Light)
    {
        palette.text = {0.12F, 0.15F, 0.20F, 1.0F};
        palette.textDisabled = {0.43F, 0.47F, 0.53F, 1.0F};
        palette.windowBg = {0.94F, 0.95F, 0.97F, 1.0F};
        palette.childBg = {0.97F, 0.98F, 0.99F, 1.0F};
        palette.popupBg = {0.99F, 0.99F, 1.0F, 1.0F};
        palette.border = {0.72F, 0.75F, 0.80F, 1.0F};
        palette.frameBg = {0.88F, 0.90F, 0.93F, 1.0F};
        palette.frameHovered = {0.80F, 0.85F, 0.91F, 1.0F};
        palette.frameActive = {0.72F, 0.80F, 0.90F, 1.0F};
        palette.titleBg = {0.86F, 0.88F, 0.92F, 1.0F};
        palette.titleActive = {0.80F, 0.84F, 0.90F, 1.0F};
        palette.menuBarBg = {0.89F, 0.91F, 0.94F, 1.0F};
        palette.scrollbarBg = {0.91F, 0.92F, 0.94F, 1.0F};
        palette.scrollbarGrab = {0.67F, 0.71F, 0.77F, 1.0F};
        palette.scrollbarGrabHovered = {0.55F, 0.61F, 0.70F, 1.0F};
        palette.scrollbarGrabActive = {0.43F, 0.51F, 0.63F, 1.0F};
        palette.checkMark = {0.10F, 0.36F, 0.72F, 1.0F};
        palette.sliderGrab = {0.16F, 0.43F, 0.78F, 1.0F};
        palette.sliderGrabActive = {0.10F, 0.34F, 0.66F, 1.0F};
        palette.button = {0.82F, 0.87F, 0.93F, 1.0F};
        palette.buttonHovered = {0.72F, 0.82F, 0.93F, 1.0F};
        palette.buttonActive = {0.62F, 0.76F, 0.91F, 1.0F};
        palette.header = {0.82F, 0.87F, 0.93F, 1.0F};
        palette.headerHovered = {0.72F, 0.82F, 0.93F, 1.0F};
        palette.headerActive = {0.62F, 0.76F, 0.91F, 1.0F};
        palette.separator = {0.74F, 0.77F, 0.82F, 1.0F};
        palette.resizeGrip = {0.30F, 0.48F, 0.68F, 0.35F};
        palette.tab = {0.82F, 0.85F, 0.90F, 1.0F};
        palette.tabHovered = {0.67F, 0.78F, 0.91F, 1.0F};
        palette.tabActive = {0.73F, 0.81F, 0.91F, 1.0F};
        palette.selection = {0.30F, 0.52F, 0.78F, 0.28F};
        palette.accent = {0.10F, 0.36F, 0.72F, 1.0F};
        palette.canvasBackground = {0.90F, 0.92F, 0.95F, 1.0F};
        palette.warning = {0.66F, 0.38F, 0.04F, 1.0F};
        palette.error = {0.76F, 0.16F, 0.14F, 1.0F};
        palette.success = {0.10F, 0.48F, 0.25F, 1.0F};
        palette.info = {0.12F, 0.38F, 0.68F, 1.0F};
        palette.logDebug = {0.38F, 0.43F, 0.50F, 1.0F};
        palette.viewportGrid = {0.80F, 0.82F, 0.86F, 1.00F};
        palette.viewportAxis = {0.39F, 0.43F, 0.51F, 1.00F};
        palette.missingTexture = {0.62F, 0.34F, 0.08F, 1.00F};
        palette.entityOutline = {0.18F, 0.20F, 0.24F, 1.00F};
        palette.entitySelected = {0.72F, 0.42F, 0.02F, 1.00F};
        palette.entitySelectedLabel = {0.52F, 0.30F, 0.02F, 1.00F};
        palette.uiCanvasOutline = {0.04F, 0.42F, 0.75F, 0.75F};
        palette.uiPanelOutline = {0.24F, 0.30F, 0.40F, 0.75F};
        palette.uiButtonDisabledOutline = {0.40F, 0.42F, 0.46F, 0.85F};
        palette.uiButtonPressedOutline = {0.55F, 0.34F, 0.04F, 1.00F};
        palette.uiButtonHoveredOutline = {0.04F, 0.38F, 0.70F, 1.00F};
        palette.uiButtonOutline = {0.15F, 0.20F, 0.28F, 1.00F};
        palette.uiButtonText = {0.08F, 0.10F, 0.14F, 1.00F};
        palette.physicsSensor = {0.02F, 0.48F, 0.68F, 1.00F};
        palette.physicsSolid = {0.72F, 0.34F, 0.06F, 1.00F};
        palette.gizmoRotate = {0.70F, 0.40F, 0.02F, 1.00F};
        palette.gizmoRotateHandle = {0.60F, 0.35F, 0.03F, 1.00F};
        palette.gizmoRotateLabel = {0.54F, 0.31F, 0.02F, 1.00F};
        palette.gizmoMoveX = {0.78F, 0.12F, 0.12F, 1.00F};
        palette.gizmoMoveY = {0.08F, 0.48F, 0.22F, 1.00F};
        palette.gizmoScaleX = {0.75F, 0.38F, 0.03F, 1.00F};
        palette.gizmoScaleY = {0.05F, 0.40F, 0.72F, 1.00F};
        palette.gizmoPivot = {0.60F, 0.38F, 0.02F, 1.00F};
        palette.scriptDiagnostic = {0.68F, 0.26F, 0.10F, 1.00F};
        return palette;
    }

    palette.text = {0.88F, 0.90F, 0.94F, 1.0F};
    palette.textDisabled = {0.53F, 0.57F, 0.64F, 1.0F};
    palette.windowBg = {0.075F, 0.086F, 0.12F, 1.0F};
    palette.childBg = {0.09F, 0.105F, 0.145F, 1.0F};
    palette.popupBg = {0.11F, 0.125F, 0.17F, 1.0F};
    palette.border = {0.23F, 0.26F, 0.33F, 1.0F};
    palette.frameBg = {0.14F, 0.16F, 0.21F, 1.0F};
    palette.frameHovered = {0.20F, 0.24F, 0.32F, 1.0F};
    palette.frameActive = {0.25F, 0.31F, 0.42F, 1.0F};
    palette.titleBg = {0.055F, 0.065F, 0.09F, 1.0F};
    palette.titleActive = {0.10F, 0.12F, 0.17F, 1.0F};
    palette.menuBarBg = {0.09F, 0.105F, 0.145F, 1.0F};
    palette.scrollbarBg = {0.06F, 0.07F, 0.10F, 1.0F};
    palette.scrollbarGrab = {0.28F, 0.32F, 0.40F, 1.0F};
    palette.scrollbarGrabHovered = {0.38F, 0.44F, 0.54F, 1.0F};
    palette.scrollbarGrabActive = {0.48F, 0.56F, 0.68F, 1.0F};
    palette.checkMark = {0.36F, 0.67F, 0.98F, 1.0F};
    palette.sliderGrab = {0.28F, 0.55F, 0.88F, 1.0F};
    palette.sliderGrabActive = {0.38F, 0.65F, 0.98F, 1.0F};
    palette.button = {0.17F, 0.21F, 0.29F, 1.0F};
    palette.buttonHovered = {0.23F, 0.31F, 0.43F, 1.0F};
    palette.buttonActive = {0.28F, 0.39F, 0.54F, 1.0F};
    palette.header = {0.17F, 0.22F, 0.31F, 1.0F};
    palette.headerHovered = {0.23F, 0.32F, 0.45F, 1.0F};
    palette.headerActive = {0.28F, 0.40F, 0.57F, 1.0F};
    palette.separator = {0.24F, 0.28F, 0.36F, 1.0F};
    palette.resizeGrip = {0.28F, 0.50F, 0.76F, 0.35F};
    palette.tab = {0.14F, 0.17F, 0.23F, 1.0F};
    palette.tabHovered = {0.24F, 0.34F, 0.48F, 1.0F};
    palette.tabActive = {0.19F, 0.27F, 0.39F, 1.0F};
    palette.selection = {0.24F, 0.45F, 0.70F, 0.38F};
    palette.accent = {0.36F, 0.67F, 0.98F, 1.0F};
    palette.canvasBackground = {0.055F, 0.065F, 0.09F, 1.0F};
    palette.warning = {1.0F, 0.72F, 0.25F, 1.0F};
    palette.error = {1.0F, 0.38F, 0.34F, 1.0F};
    palette.success = {0.35F, 0.85F, 0.52F, 1.0F};
    palette.info = {0.40F, 0.70F, 0.98F, 1.0F};
    palette.logDebug = {0.60F, 0.66F, 0.75F, 1.0F};
        palette.viewportGrid = {0.19F, 0.21F, 0.26F, 1.00F};
        palette.viewportAxis = {0.41F, 0.45F, 0.54F, 1.00F};
        palette.missingTexture = {1.00F, 0.74F, 0.47F, 1.00F};
        palette.entityOutline = {0.05F, 0.06F, 0.09F, 1.00F};
        palette.entitySelected = {1.00F, 0.82F, 0.31F, 1.00F};
        palette.entitySelectedLabel = {1.00F, 0.88F, 0.55F, 1.00F};
        palette.uiCanvasOutline = {0.39F, 0.75F, 1.00F, 0.59F};
        palette.uiPanelOutline = {0.88F, 0.90F, 0.96F, 0.82F};
        palette.uiButtonDisabledOutline = {0.51F, 0.53F, 0.57F, 0.71F};
        palette.uiButtonPressedOutline = {1.00F, 0.88F, 0.51F, 1.00F};
        palette.uiButtonHoveredOutline = {0.47F, 0.82F, 1.00F, 1.00F};
        palette.uiButtonOutline = {0.92F, 0.94F, 0.98F, 0.90F};
        palette.uiButtonText = {1.00F, 1.00F, 1.00F, 1.00F};
        palette.physicsSensor = {0.31F, 0.86F, 1.00F, 1.00F};
        palette.physicsSolid = {1.00F, 0.61F, 0.25F, 1.00F};
        palette.gizmoRotate = {1.00F, 0.75F, 0.27F, 1.00F};
        palette.gizmoRotateHandle = {1.00F, 0.86F, 0.47F, 1.00F};
        palette.gizmoRotateLabel = {1.00F, 0.86F, 0.59F, 1.00F};
        palette.gizmoMoveX = {0.96F, 0.33F, 0.33F, 1.00F};
        palette.gizmoMoveY = {0.35F, 0.86F, 0.49F, 1.00F};
        palette.gizmoScaleX = {1.00F, 0.69F, 0.25F, 1.00F};
        palette.gizmoScaleY = {0.29F, 0.75F, 1.00F, 1.00F};
        palette.gizmoPivot = {1.00F, 0.90F, 0.51F, 1.00F};
        palette.scriptDiagnostic = {1.00F, 0.59F, 0.43F, 1.00F};
    return palette;
}
} // namespace ember
