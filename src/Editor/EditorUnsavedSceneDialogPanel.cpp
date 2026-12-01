#include "Editor/EditorUnsavedSceneDialogPanel.hpp"

#include <imgui.h>

namespace ember
{
void EditorUnsavedSceneDialogPanel::Draw(PendingSceneChange& pendingSceneChange,
    std::filesystem::path& pendingScenePath,
    const std::function<bool()>& saveScene,
    const std::function<void()>& applyPendingSceneChange)
{
    if (pendingSceneChange == PendingSceneChange::None) return;
    ImGui::OpenPopup("Unsaved Scene Changes");
    if (ImGui::BeginPopupModal("Unsaved Scene Changes", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("The current scene has unsaved changes.");
        ImGui::TextUnformatted("Save before switching scenes?");
        if (ImGui::Button("Save", ImVec2(110.0F, 0.0F)))
        {
            if (saveScene && saveScene())
            {
                if (applyPendingSceneChange) applyPendingSceneChange();
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Discard", ImVec2(110.0F, 0.0F)))
        {
            if (applyPendingSceneChange) applyPendingSceneChange();
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(110.0F, 0.0F)))
        {
            pendingSceneChange = PendingSceneChange::None;
            pendingScenePath.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
} // namespace ember
