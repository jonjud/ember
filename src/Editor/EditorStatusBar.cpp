#include "Editor/EditorStatusBar.hpp"

#include <imgui.h>

namespace ember
{
void DrawEditorStatusBar(EditorContext context)
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    constexpr float statusBarHeight = 24.0F;
    ImGui::SetNextWindowPos(
        ImVec2(viewport->WorkPos.x,
            viewport->WorkPos.y + viewport->WorkSize.y - statusBarHeight),
        ImGuiCond_Always);
    ImGui::SetNextWindowSize(
        ImVec2(viewport->WorkSize.x, statusBarHeight), ImGuiCond_Always);
    ImGui::SetNextWindowViewport(viewport->ID);
    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoDocking;
    if (ImGui::Begin("##EMBERStatusBar", nullptr, flags))
        ImGui::Text("%s", context.statusMessage.c_str());
    ImGui::End();
}
} // namespace ember
