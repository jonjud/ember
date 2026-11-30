#include "Editor/EditorDockSpacePanel.hpp"

#include <algorithm>
#include <imgui.h>
#include <imgui_internal.h>

namespace ember
{
void EditorDockSpacePanel::Draw(bool& resetLayoutRequested)

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    constexpr float statusBarHeight = 24.0F;
    const ImVec2 hostSize(viewport->WorkSize.x,
        std::max(1.0F, viewport->WorkSize.y - statusBarHeight));

    ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(hostSize, ImGuiCond_Always);
    ImGui::SetNextWindowViewport(viewport->ID);
    constexpr ImGuiWindowFlags hostFlags =
        ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground |
        ImGuiWindowFlags_NoSavedSettings;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0F, 0.0F));
    ImGui::Begin("##EMBERDockSpaceHost", nullptr, hostFlags);
    ImGui::PopStyleVar(3);

    const ImGuiID dockspaceId = ImGui::GetID("EMBERMainDockSpace");
    if (m_resetDockLayoutRequested || ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
    {
        m_resetDockLayoutRequested = false;
        ImGui::DockBuilderRemoveNode(dockspaceId);
        ImGui::DockBuilderAddNode(dockspaceId,
            static_cast<ImGuiDockNodeFlags>(
                ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode));
        ImGui::DockBuilderSetNodeSize(dockspaceId, hostSize);

        ImGuiID center = dockspaceId;
        const ImGuiID left = ImGui::DockBuilderSplitNode(
            center, ImGuiDir_Left, 0.22F, nullptr, &center);
        const ImGuiID right = ImGui::DockBuilderSplitNode(
            center, ImGuiDir_Right, 0.25F, nullptr, &center);
        const ImGuiID bottom = ImGui::DockBuilderSplitNode(
            center, ImGuiDir_Down, 0.26F, nullptr, &center);
        ImGui::DockBuilderDockWindow("Scene Hierarchy", left);
        ImGui::DockBuilderDockWindow("Asset Browser", left);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("2D Viewport", center);
        ImGui::DockBuilderDockWindow("Input Settings", bottom);
        ImGui::DockBuilderDockWindow("Project Settings", bottom);
        ImGui::DockBuilderDockWindow("Console", bottom);
        ImGui::DockBuilderFinish(dockspaceId);
    }
    ImGui::DockSpace(dockspaceId, ImVec2(0.0F, 0.0F),
        ImGuiDockNodeFlags_PassthruCentralNode);
    ImGui::End();
}
} // namespace ember
