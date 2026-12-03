#pragma once

#include "Editor/EditorContext.hpp"
#include "Engine/UI/UIInputRouter2D.hpp"

#include <imgui.h>

namespace ember
{
void DrawViewportUIOverlay(
    EditorContext& context,
    Scene& activeScene,
    UIInputRouter2D& uiInputRouter,
    bool isPlaying,
    const ImVec2& canvasMin,
    const ImVec2& viewportSize,
    bool hovered,
    ImDrawList* drawList,
    const EditorThemePalette& palette);
} // namespace ember
