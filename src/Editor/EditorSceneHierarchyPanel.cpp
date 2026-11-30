#include "Editor/EditorSceneHierarchyPanel.hpp"
#include "Engine/Scene/AudioComponents2D.hpp"
#include "Engine/Physics/PhysicsComponents2D.hpp"

#include <imgui.h>

#include <cstdio>
#include <string>
#include <vector>

namespace ember
{
void EditorSceneHierarchyPanel::Draw(EditorContext& context, EntityId& selectedEntity,
    bool sceneDirty,
    const std::function<void()>& createEntity,
    const std::function<void()>& markSceneDirty,
    const std::function<void()>& duplicateSelectedEntity,
    const std::function<void()>& deleteSelectedEntity)
{
    ImGui::SetNextWindowPos(ImVec2(0.0F, 24.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(280.0F, 590.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Scene Hierarchy"))
    {
        Scene& activeScene = context.scene;
        ImGui::Text("%s%s", activeScene.GetName().c_str(),
            (!context.isPlaying && sceneDirty) ? " *" : "");
        ImGui::SameLine();
        ImGui::BeginDisabled(context.isPlaying);
        if (ImGui::SmallButton("+")) createEntity();
        ImGui::EndDisabled();
        ImGui::Separator();

        const std::vector<EntityId> orderedIds = activeScene.GetEntityIds();
        const ImGuiIO& selectionIO = ImGui::GetIO();
        const auto drawHierarchyEntity = [&context, &activeScene, &orderedIds,
            &selectionIO, &selectedEntity, &markSceneDirty]
            (auto&& drawSelf, EntityId id) -> void
        {
            Entity* entity = activeScene.FindEntity(id);
            if (entity == nullptr) return;

            char label[160]{};
            std::snprintf(label, sizeof(label), "%s##%llu",
                entity->GetName().c_str(), static_cast<unsigned long long>(id));
            if (ImGui::Selectable(label, context.selection.Contains(id)))
            {
                if (selectionIO.KeyShift)
                    context.selection.SelectRange(orderedIds, id, selectionIO.KeyCtrl);
                else if (selectionIO.KeyCtrl)
                    context.selection.Toggle(id);
                else
                    context.selection.SelectOnly(id);
                selectedEntity = context.selection.Primary();
            }

            if (!context.isPlaying && ImGui::BeginDragDropSource())
            {
                ImGui::SetDragDropPayload("EMBER_ENTITY_ID", &id, sizeof(id));
                ImGui::TextUnformatted(entity->GetName().c_str());
                ImGui::EndDragDropSource();
            }
            if (!context.isPlaying && ImGui::BeginDragDropTarget())
            {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("EMBER_ENTITY_ID"))
                {
                    if (payload->DataSize == static_cast<int>(sizeof(EntityId)))
                    {
                        const EntityId draggedId = *static_cast<const EntityId*>(payload->Data);
                        if (activeScene.SetParent(draggedId, id)) markSceneDirty();
                    }
                }
                ImGui::EndDragDropTarget();
            }
            if (ImGui::BeginPopupContextItem("EntityHierarchyContext"))
            {
                const bool hasParent = entity->GetParentId() != 0;
                ImGui::BeginDisabled(!hasParent || context.isPlaying);
                if (ImGui::MenuItem("Unparent") &&
                    activeScene.SetParent(id, 0)) markSceneDirty();
                ImGui::EndDisabled();
                ImGui::EndPopup();
            }

            ImGui::Indent(14.0F);
            for (const EntityId childId : activeScene.GetChildren(id))
                drawSelf(drawSelf, childId);
            ImGui::Unindent(14.0F);
        };
        for (const EntityId rootId : activeScene.GetRootEntityIds())
            drawHierarchyEntity(drawHierarchyEntity, rootId);

        if (activeScene.IsEmpty()) ImGui::TextDisabled("No entities. Press + to create one.");
        else if (!context.isPlaying)
        {
            if (context.selection.Size() > 1)
                ImGui::TextDisabled("%zu entities selected", context.selection.Size());
            ImGui::BeginDisabled(context.selection.Empty());
            if (ImGui::Button("Duplicate Selected")) duplicateSelectedEntity();
            ImGui::SameLine();
            if (ImGui::Button("Delete Selected")) deleteSelectedEntity();
            ImGui::EndDisabled();
            ImGui::TextDisabled("Shortcuts: Ctrl/Shift+Click select | Ctrl+A all | Ctrl+D duplicate | Delete remove");
        }
        else
        {
            Entity* selected = activeScene.FindEntity(selectedEntity);
            const auto* audioSource = selected != nullptr
                ? selected->GetComponent<AudioSource2D>() : nullptr;
            if (audioSource != nullptr)
            {
                ImGui::SeparatorText("Audio Runtime");
                const bool hasRuntimeAudio = activeScene.HasAudioSource(selectedEntity);
                const bool isPlaying = activeScene.IsAudioSourcePlaying(selectedEntity);
                ImGui::TextDisabled("Asset: %s", audioSource->audioAssetId.empty()
                    ? "None" : audioSource->audioAssetId.c_str());
                ImGui::BeginDisabled(!hasRuntimeAudio);
                if (isPlaying)
                {
                    if (ImGui::Button("Stop Audio"))
                    {
                        if (activeScene.StopAudioSource(selectedEntity))
                            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                "Stopped AudioSource2D on Entity %llu",
                                static_cast<unsigned long long>(selectedEntity));
                    }
                }
                else if (ImGui::Button("Play Audio"))
                {
                    if (activeScene.PlayAudioSource(selectedEntity))
                        std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                            "Played AudioSource2D on Entity %llu",
                            static_cast<unsigned long long>(selectedEntity));
                    else
                        std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                            "Could not play AudioSource2D on Entity %llu",
                            static_cast<unsigned long long>(selectedEntity));
                }
                ImGui::EndDisabled();
                if (!hasRuntimeAudio)
                    ImGui::TextDisabled("No runtime sound loaded; check AudioSource2D settings and diagnostics.");
            }

            const auto& audioDiagnostics = activeScene.GetAudioDiagnostics();
            if (!audioDiagnostics.empty() && ImGui::TreeNode("Audio Diagnostics"))
            {
                for (const std::string& diagnostic : audioDiagnostics)
                    ImGui::BulletText("%s", diagnostic.c_str());
                ImGui::TreePop();
            }
        }
    }
    ImGui::End();
}
} // namespace ember
