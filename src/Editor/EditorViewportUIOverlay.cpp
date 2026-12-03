#include "Editor/EditorViewportUIOverlay.hpp"

#include "Engine/UI/UILayout2D.hpp"

#include <algorithm>
#include <cmath>

namespace ember
{
namespace
{
ImU32 ToImU32(const EditorColor& color)
{
    return ImGui::ColorConvertFloat4ToU32(
        ImVec4(color.r, color.g, color.b, color.a));
}
} // namespace

void DrawViewportUIOverlay(
    EditorContext& context,
    Scene& activeScene,
    UIInputRouter2D& uiInputRouter,
    bool isPlaying,
    const ImVec2& canvasMin,
    const ImVec2& viewportSize,
    bool hovered,
    ImDrawList* drawList,
    const EditorThemePalette& palette)
{
        // UI Canvas is a screen-space layer rendered after world entities.
        // The first active, valid Canvas in stable EntityId order defines the
        // reference resolution for all enabled UI panels in this Scene.
        const UICanvas2D* activeCanvas = nullptr;
        activeScene.ForEachEntity([&](const Entity& entity)
        {
            if (activeCanvas != nullptr || !entity.IsActive()) return;
            const auto* canvas = entity.GetComponent<UICanvas2D>();
            if (canvas != nullptr && canvas->enabled && canvas->IsConfigurationValid())
                activeCanvas = canvas;
        });
        if (isPlaying && activeCanvas != nullptr)
        {
            const ImVec2 pointer = ImGui::GetIO().MousePos;
            uiInputRouter.Update(
                activeScene,
                activeCanvas,
                {viewportSize.x, viewportSize.y},
                {pointer.x - canvasMin.x, pointer.y - canvasMin.y},
                ImGui::IsMouseDown(ImGuiMouseButton_Left),
                ImGui::IsMouseClicked(ImGuiMouseButton_Left),
                ImGui::IsMouseReleased(ImGuiMouseButton_Left),
                hovered);
            for (const UIButtonClickedEvent2D& event : uiInputRouter.GetEvents())
            {
                (void)activeScene.DispatchUIButtonClicked(event.entity);
                SetEditorStatusMessage(context.statusMessage,
                    "UI Button clicked: Entity %llu",
                    static_cast<unsigned long long>(event.entity));
            }
        }
        else
        {
            uiInputRouter.Reset();
        }

        if (activeCanvas != nullptr)
        {
            UICanvasLayout2D uiLayout;
            if (ResolveUICanvasLayout(*activeCanvas,
                {viewportSize.x, viewportSize.y}, uiLayout))
            {
                const ImVec2 uiCanvasMin{
                    canvasMin.x + uiLayout.origin.x,
                    canvasMin.y + uiLayout.origin.y
                };
                const ImVec2 uiCanvasMax{
                    uiCanvasMin.x + activeCanvas->referenceResolution.x * uiLayout.scale,
                    uiCanvasMin.y + activeCanvas->referenceResolution.y * uiLayout.scale
                };
                drawList->AddRect(uiCanvasMin, uiCanvasMax,
                    ToImU32(palette.uiCanvasOutline), 0.0F, 0, 1.0F);

                activeScene.ForEachEntity([&](const Entity& entity)
                {
                    if (!entity.IsActive()) return;
                    const auto* panel = entity.GetComponent<UIPanel2D>();
                    if (panel == nullptr || !panel->enabled) return;

                    UIRect2D panelRect;
                    if (!ResolveUIPanelRect(*panel, uiLayout, panelRect)) return;

                    const ImVec2 minimum{
                        canvasMin.x + panelRect.position.x,
                        canvasMin.y + panelRect.position.y
                    };
                    const ImVec2 maximum{
                        minimum.x + panelRect.size.x,
                        minimum.y + panelRect.size.y
                    };
                    const ImU32 fill = IM_COL32(
                        static_cast<int>(std::lround(panel->red * 255.0F)),
                        static_cast<int>(std::lround(panel->green * 255.0F)),
                        static_cast<int>(std::lround(panel->blue * 255.0F)),
                        static_cast<int>(std::lround(panel->alpha * 255.0F)));
                    drawList->AddRectFilled(minimum, maximum, fill);
                    drawList->AddRect(minimum, maximum, ToImU32(palette.uiPanelOutline));
                });

                activeScene.ForEachEntity([&](const Entity& entity)
                {
                    if (!entity.IsActive()) return;
                    if (const auto* button = entity.GetComponent<UIButton2D>();
                        button != nullptr && button->enabled && button->IsConfigurationValid())
                    {
                        const ImVec2 minimum{canvasMin.x + uiLayout.origin.x + button->position.x * uiLayout.scale,
                            canvasMin.y + uiLayout.origin.y + button->position.y * uiLayout.scale};
                        const ImVec2 maximum{minimum.x + button->size.x * uiLayout.scale,
                            minimum.y + button->size.y * uiLayout.scale};
                        const UIButtonInteractionState2D& interaction =
                            uiInputRouter.GetState(entity.GetId());
                        const float highlight = interaction.pressed ? 0.16F :
                            (interaction.hovered ? 0.08F : 0.0F);
                        const ImU32 fill = IM_COL32(
                            static_cast<int>(std::lround(std::clamp(button->red + highlight, 0.0F, 1.0F) * 255.0F)),
                            static_cast<int>(std::lround(std::clamp(button->green + highlight, 0.0F, 1.0F) * 255.0F)),
                            static_cast<int>(std::lround(std::clamp(button->blue + highlight, 0.0F, 1.0F) * 255.0F)),
                            static_cast<int>(std::lround(button->alpha * 255.0F)));
                        const ImU32 outline = !button->interactable
                            ? ToImU32(palette.uiButtonDisabledOutline)
                            : (interaction.pressed ? ToImU32(palette.uiButtonPressedOutline)
                                : (interaction.hovered ? ToImU32(palette.uiButtonHoveredOutline)
                                    : ToImU32(palette.uiButtonOutline)));
                        drawList->AddRectFilled(minimum, maximum, fill, 5.0F);
                        drawList->AddRect(minimum, maximum, outline, 5.0F, 0,
                            interaction.hovered || interaction.pressed ? 2.5F : 1.0F);
                        const ImVec2 textSize=ImGui::CalcTextSize(button->text.c_str());
                        const ImVec2 textPos{minimum.x + (maximum.x-minimum.x-textSize.x)/2.0F,
                            minimum.y + (maximum.y-minimum.y-textSize.y)/2.0F};
                        drawList->AddText(textPos, ToImU32(palette.uiButtonText), button->text.c_str());
                    }
                    if (const auto* label = entity.GetComponent<UIText2D>();
                        label != nullptr && label->enabled && label->IsConfigurationValid())
                    {
                        const ImVec2 textPos{canvasMin.x + uiLayout.origin.x + label->position.x * uiLayout.scale,
                            canvasMin.y + uiLayout.origin.y + label->position.y * uiLayout.scale};
                        const ImU32 color=IM_COL32(
                            static_cast<int>(std::lround(label->red*255.0F)),
                            static_cast<int>(std::lround(label->green*255.0F)),
                            static_cast<int>(std::lround(label->blue*255.0F)),
                            static_cast<int>(std::lround(label->alpha*255.0F)));
                        drawList->AddText(ImGui::GetFont(), label->fontSize*uiLayout.scale,
                            textPos, color, label->text.c_str());
                    }
                });
            }
        }


}
} // namespace ember
