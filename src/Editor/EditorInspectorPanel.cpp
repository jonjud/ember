#include "Editor/EditorInspectorPanel.hpp"
#include "Editor/MultiEdit.hpp"
#include "Editor/EditorDockSpacePanel.hpp"
#include "Editor/EditorTheme.hpp"
#include "Editor/EditorThemePreferences.hpp"
#include "Editor/EditorThemeFile.hpp"
#include "Editor/EditorStudioBranding.hpp"
#include "Editor/KnowledgeHub.hpp"
#include "Editor/ClangdDiscovery.hpp"
#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"
#include "Editor/EditorCodeRelationshipGraphPanel.hpp"

#include "Engine/Scene/SceneSerializer.hpp"
#include "Engine/Core/FileSystem.hpp"
#include "Engine/Physics/PhysicsComponentRegistration.hpp"
#include "Engine/Physics/PhysicsComponents2D.hpp"
#include "Engine/Scene/AnimationComponents2D.hpp"
#include "Engine/Scene/AnimationComponentRegistration.hpp"
#include "Engine/Scene/AudioComponentRegistration.hpp"
#include "Engine/Scripting/ScriptComponentRegistration.hpp"
#include "Engine/Scripting/LuaScriptRuntime.hpp"
#include "Engine/UI/UIComponentRegistration.hpp"
#include "Engine/UI/UILayout2D.hpp"
#include "Engine/Platform/Input.hpp"
#include "Engine/Project/ProjectConfigurationStore.hpp"
#include "Engine/Project/ProjectExporter.hpp"
#include "Engine/Project/ProjectTemplateService.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <vector>
#include <string>
#include <string_view>
#include <string_view>
#include <filesystem>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif


namespace
{
std::string DocumentationTopicForComponent(std::string_view componentId)
{
    if (componentId.find("joint") != std::string_view::npos) return "joints-design";
    if (componentId.find("collider") != std::string_view::npos) return "multiple-colliders";
    if (componentId.find("physics") != std::string_view::npos) return "physics-design";
    if (componentId.find("audio") != std::string_view::npos) return "audio-design";
    if (componentId.find("script") != std::string_view::npos) return "scripting-design";
    if (componentId.find("ui") != std::string_view::npos || componentId.find("button") != std::string_view::npos) return "ui-verification";
    return "architecture";
}
} // namespace

namespace ember
{
void EditorInspectorPanel::Draw(
    EditorContext& context,
    EntityId& selectedEntity,
    const HelpCallback& openContextualHelp,
    const DirtyCallback& markSceneDirty,
    const EditCallback& trackInspectorEdit)
{

    ImGui::SetNextWindowPos(ImVec2(1080.0F, 24.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360.0F, 590.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Inspector"))
    {
        Scene& activeScene = context.scene;
        ImGui::BeginDisabled(context.isPlaying);
        Entity* entity = activeScene.FindEntity(selectedEntity);
        if (context.selection.Size() > 1)
        {
            EditorInspectorPanel::DrawMultiSelection(
                context, activeScene, openContextualHelp,
                markSceneDirty, trackInspectorEdit);
        }
        else if (entity == nullptr)
        {
            ImGui::TextDisabled("Select an entity to inspect its properties.");
        }
        else
        {
            char name[128]{};
            std::snprintf(name, sizeof(name), "%s", entity->GetName().c_str());
            if (ImGui::InputText("Name", name, sizeof(name)))
            {
                entity->SetName(name);
                markSceneDirty();
            }

            bool active = entity->IsActive();
            if (ImGui::Checkbox("Active", &active))
            {
                entity->SetActive(active);
                markSceneDirty();
            }

            ImGui::SeparatorText("Transform");
            auto& transform = entity->GetTransform();
            trackInspectorEdit(ImGui::DragFloat2("Position", &transform.position.x, 0.1F));
            trackInspectorEdit(ImGui::DragFloat2("Scale", &transform.scale.x, 0.01F));
            trackInspectorEdit(ImGui::DragFloat("Rotation (rad)", &transform.rotation, 0.01F));

            ImGui::SeparatorText("Movement");
            auto& movement = entity->GetMovementComponent();
            if (ImGui::Checkbox("Enable keyboard movement", &movement.enabled)) markSceneDirty();
            trackInspectorEdit(ImGui::DragFloat("Movement speed", &movement.speed, 1.0F, 0.0F, 2000.0F));

            ImGui::SeparatorText("Renderer");
            auto& render = entity->GetRenderComponent();
            if (ImGui::Checkbox("Visible", &render.visible)) markSceneDirty();
            trackInspectorEdit(ImGui::DragFloat2("Size", &render.size.x, 0.5F, 0.0F, 4096.0F));
            int color[4]{render.red, render.green, render.blue, render.alpha};
            if (ImGui::InputInt4("Tint RGBA", color))
            {
                render.red = static_cast<std::uint8_t>(std::clamp(color[0], 0, 255));
                render.green = static_cast<std::uint8_t>(std::clamp(color[1], 0, 255));
                render.blue = static_cast<std::uint8_t>(std::clamp(color[2], 0, 255));
                render.alpha = static_cast<std::uint8_t>(std::clamp(color[3], 0, 255));
                markSceneDirty();
            }
            trackInspectorEdit(ImGui::DragInt("Sorting Order", &render.sortingOrder));
            if (ImGui::Checkbox("Flip X", &render.flipX)) markSceneDirty();
            if (ImGui::Checkbox("Flip Y", &render.flipY)) markSceneDirty();
            if (ImGui::DragFloat2("Physics Pivot", &render.pivot.x, 0.01F, 0.0F, 1.0F))
            {
                render.pivot.x = std::clamp(render.pivot.x, 0.0F, 1.0F);
                render.pivot.y = std::clamp(render.pivot.y, 0.0F, 1.0F);
                render.legacyPivot = false;
                markSceneDirty();
            }

            ImGui::SeparatorText("Components");
            for (const auto& component : entity->GetComponents())
            {
                const auto* info = context.componentRegistry.Find(*component);
                const char* displayName = info ? info->displayName.c_str() : "Unknown Component";
                ImGui::PushID(component.get());
                if (ImGui::TreeNode(displayName))
                {
                    const auto* properties = context.componentRegistry.FindProperties(*component);
                    if (properties != nullptr)
                    {
                        for (const auto& property : *properties)
                        {
                            ImGui::PushID(property.id.c_str());
                            const std::string propertyHelpTopic = info != nullptr
                                ? DocumentationTopicForComponent(info->id) : "architecture";
                            if (ImGui::SmallButton("?")) openContextualHelp(propertyHelpTopic);
                            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Help: %s", property.displayName.c_str());
                            ImGui::SameLine();
                            switch (property.type)
                            {
                            case ComponentPropertyType::Boolean:
                            {
                                bool value = property.get(*component).get<bool>();
                                if (ImGui::Checkbox(property.displayName.c_str(), &value) &&
                                    property.set(*component, nlohmann::json(value)))
                                    markSceneDirty();
                                break;
                            }
                            case ComponentPropertyType::Integer:
                            {
                                int value = property.get(*component).get<int>();
                                const bool changed = ImGui::DragInt(property.displayName.c_str(), &value);
                                const bool applied = changed && property.set(*component, nlohmann::json(value));
                                trackInspectorEdit(applied);
                                break;
                            }
                            case ComponentPropertyType::Float:
                            {
                                float value = property.get(*component).get<float>();
                                const bool changed = ImGui::DragFloat(property.displayName.c_str(), &value, 0.05F);
                                const bool applied = changed && property.set(*component, nlohmann::json(value));
                                trackInspectorEdit(applied);
                                break;
                            }
                            case ComponentPropertyType::String:
                            {
                                const std::string current = property.get(*component).get<std::string>();
                                if (property.id == "audio_asset_id")
                                {
                                    const AssetMetadata* currentAsset = context.assetRegistry.Find(current);
                                    const std::string preview = current.empty() ? "None"
                                        : (currentAsset != nullptr && currentAsset->type == AssetType::Audio
                                            ? currentAsset->source.generic_string()
                                            : "Missing Audio asset: " + current);
                                    if (ImGui::BeginCombo(property.displayName.c_str(), preview.c_str()))
                                    {
                                        if (ImGui::Selectable("None", current.empty()) &&
                                            property.set(*component, nlohmann::json(std::string{})))
                                            markSceneDirty();
                                        std::vector<const AssetMetadata*> audioAssets;
                                        for (const auto& [assetId, metadata] : context.assetRegistry.GetAssets())
                                        {
                                            (void)assetId;
                                            if (metadata.type != AssetType::Audio) continue;
                                            const auto path = context.assetRegistry.GetDirectory().Resolve(metadata.source);
                                            std::error_code pathError;
                                            if (!path || !std::filesystem::exists(*path, pathError) || pathError)
                                                continue;
                                            audioAssets.push_back(&metadata);
                                        }
                                        std::sort(audioAssets.begin(), audioAssets.end(),
                                            [](const AssetMetadata* left, const AssetMetadata* right)
                                            {
                                                return left->source.generic_string() < right->source.generic_string();
                                            });
                                        for (const AssetMetadata* metadata : audioAssets)
                                        {
                                            const std::string label = metadata->source.generic_string() + " (" +
                                                metadata->assetId + ")##" + metadata->assetId;
                                            const bool selected = metadata->assetId == current;
                                            if (ImGui::Selectable(label.c_str(), selected) &&
                                                property.set(*component, nlohmann::json(metadata->assetId)))
                                                markSceneDirty();
                                            if (selected) ImGui::SetItemDefaultFocus();
                                        }
                                        ImGui::EndCombo();
                                    }
                                    ImGui::TextDisabled("Choose an imported Audio asset from the project Asset Browser.");
                                }

                                else if (property.id == "script_asset_id")
                                {
                                    const AssetMetadata* currentAsset = context.assetRegistry.Find(current);
                                    const std::string preview = current.empty() ? "None"
                                        : (currentAsset != nullptr && currentAsset->type == AssetType::Script
                                            ? currentAsset->source.generic_string() + " [" +
                                                (currentAsset->scriptLanguage.empty() ? "Unassigned" : currentAsset->scriptLanguage) + "]"
                                            : "Missing Script asset: " + current);
                                    if (ImGui::BeginCombo(property.displayName.c_str(), preview.c_str()))
                                    {
                                        if (ImGui::Selectable("None", current.empty()) &&
                                            property.set(*component, nlohmann::json(std::string{})))
                                            markSceneDirty();
                                        std::vector<const AssetMetadata*> scriptAssets;
                                        for (const auto& [assetId, metadata] : context.assetRegistry.GetAssets())
                                        {
                                            (void)assetId;
                                            if (metadata.type != AssetType::Script) continue;
                                            const auto path = context.assetRegistry.GetDirectory().Resolve(metadata.source);
                                            std::error_code pathError;
                                            if (!path || !std::filesystem::is_regular_file(*path, pathError) || pathError)
                                                continue;
                                            scriptAssets.push_back(&metadata);
                                        }
                                        std::sort(scriptAssets.begin(), scriptAssets.end(),
                                            [](const AssetMetadata* left, const AssetMetadata* right)
                                            {
                                                return left->source.generic_string() < right->source.generic_string();
                                            });
                                        for (const AssetMetadata* metadata : scriptAssets)
                                        {
                                            const std::string label = metadata->source.generic_string() +
                                                " (" + metadata->assetId + ")##" + metadata->assetId;
                                            const bool selected = metadata->assetId == current;
                                            if (ImGui::Selectable(label.c_str(), selected) &&
                                                property.set(*component, nlohmann::json(metadata->assetId)))
                                                markSceneDirty();
                                            if (selected) ImGui::SetItemDefaultFocus();
                                        }
                                        ImGui::EndCombo();
                                    }
                                    if (currentAsset != nullptr && currentAsset->type == AssetType::Script &&
                                        currentAsset->scriptLanguage == "lua")
                                        ImGui::TextDisabled("Lua 5.5.1 backend is available for this Script in Play Mode.");
                                    else if (currentAsset != nullptr && currentAsset->type == AssetType::Script)
                                        ImGui::TextDisabled("No matching runtime backend is available yet. This Script will not execute in Play Mode.");
                                    else
                                        ImGui::TextDisabled("Choose an imported Script asset. The language tag selects its runtime backend.");
                                }
                                else
                                {
                                    char value[4097]{};
                                    std::snprintf(value, sizeof(value), "%s", current.c_str());
                                    if (ImGui::InputTextMultiline(property.displayName.c_str(), value,
                                        sizeof(value), ImVec2(-1.0F, 72.0F)) &&
                                        property.set(*component, nlohmann::json(value)))
                                        markSceneDirty();
                                }
                                break;
                            }
                            case ComponentPropertyType::Vector2:
                            {
                                const auto current = property.get(*component);
                                float value[2]{current.at(0).get<float>(), current.at(1).get<float>()};
                                const bool changed = ImGui::DragFloat2(property.displayName.c_str(), value, 0.05F);
                                const bool applied = changed && property.set(
                                    *component, nlohmann::json::array({value[0], value[1]}));
                                trackInspectorEdit(applied);
                                break;
                            }
                            case ComponentPropertyType::EntityReference:
                            {
                                const EntityId current = property.get(*component).get<EntityId>();
                                const Entity* currentTarget = activeScene.FindEntity(current);
                                const std::string preview = currentTarget == nullptr
                                    ? "None" : currentTarget->GetName() + " (#" + std::to_string(current) + ")";
                                if (ImGui::BeginCombo(property.displayName.c_str(), preview.c_str()))
                                {
                                    if (ImGui::Selectable("None", current == 0) &&
                                        property.set(*component, nlohmann::json(std::uint64_t{0})))
                                        markSceneDirty();
                                    for (const EntityId candidateId : activeScene.GetEntityIds())
                                    {
                                        if (candidateId == entity->GetId()) continue;
                                        const Entity* candidate = activeScene.FindEntity(candidateId);
                                        if (candidate == nullptr) continue;
                                        const std::string label = candidate->GetName() +
                                            " (#" + std::to_string(candidateId) + ")";
                                        const bool selected = candidateId == current;
                                        if (ImGui::Selectable(label.c_str(), selected) &&
                                            property.set(*component, nlohmann::json(candidateId)))
                                            markSceneDirty();
                                        if (selected) ImGui::SetItemDefaultFocus();
                                    }
                                    ImGui::EndCombo();
                                }
                                break;
                            }
                            case ComponentPropertyType::Enumeration:
                            {
                                const int current = property.get(*component).get<int>();
                                const char* preview = "Unknown";
                                for (const auto& option : property.enumValues)
                                    if (option.first == current) preview = option.second.c_str();
                                if (ImGui::BeginCombo(property.displayName.c_str(), preview))
                                {
                                    for (const auto& option : property.enumValues)
                                    {
                                        const bool selected = option.first == current;
                                        if (ImGui::Selectable(option.second.c_str(), selected) &&
                                            property.set(*component, nlohmann::json(option.first)))
                                            markSceneDirty();
                                        if (selected) ImGui::SetItemDefaultFocus();
                                    }
                                    ImGui::EndCombo();
                                }
                                break;
                            }
                            }
                            ImGui::PopID();
                        }
                    }
                    if (ImGui::SmallButton("Remove Component"))
                    {
                        (void)entity->RemoveComponent(component.get());
                        markSceneDirty();
                        ImGui::TreePop();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::TreePop();
                }
                ImGui::PopID();
            }

            if (auto* colliderSet = entity->GetComponent<ColliderSet2D>())
            {
                ImGui::SeparatorText("Collider Set 2D");
                if (ImGui::SmallButton("Add Box Collider"))
                {
                    (void)colliderSet->AddBoxCollider();
                    markSceneDirty();
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Add Circle Collider"))
                {
                    (void)colliderSet->AddCircleCollider();
                    markSceneDirty();
                }

                std::optional<Collider2D> pendingDuplicate;
                ColliderId pendingRemoval = 0;
                for (std::size_t index = 0; index < colliderSet->colliders.size(); ++index)
                {
                    Collider2D& collider = colliderSet->colliders[index];
                    ImGui::PushID(static_cast<int>(index));
                    const char* shapeName = collider.shape == ColliderShape2D::Box ? "Box" : "Circle";
                    char colliderLabel[64]{};
                    std::snprintf(colliderLabel, sizeof(colliderLabel),
                        "Collider %zu (%s)", index + 1, shapeName);
                    if (ImGui::TreeNode(colliderLabel))
                    {
                        ImGui::Text("Stable ID: %llu",
                            static_cast<unsigned long long>(collider.id));
                        if (collider.shape == ColliderShape2D::Box)
                        {
                            trackInspectorEdit(ImGui::DragFloat2("Half Extents", &collider.halfExtents.x,
                                0.1F, 0.001F, 100000.0F));
                            trackInspectorEdit(ImGui::DragFloat("Rotation (rad)", &collider.rotation,
                                0.01F));
                        }
                        else
                        {
                            trackInspectorEdit(ImGui::DragFloat("Radius", &collider.radius,
                                0.1F, 0.001F, 100000.0F));
                        }
                        trackInspectorEdit(ImGui::DragFloat2("Offset", &collider.offset.x, 0.1F));
                        trackInspectorEdit(ImGui::DragFloat("Density", &collider.density, 0.01F,
                            0.0F, 100000.0F));
                        trackInspectorEdit(ImGui::DragFloat("Friction", &collider.friction, 0.01F,
                            0.0F, 100000.0F));
                        trackInspectorEdit(ImGui::DragFloat("Restitution", &collider.restitution, 0.01F,
                            0.0F, 100000.0F));
                        if (ImGui::Checkbox("Is Sensor", &collider.isSensor))
                            markSceneDirty();

                        int categoryBits = static_cast<int>(collider.categoryBits);
                        if (ImGui::InputInt("Category Bits", &categoryBits))
                        {
                            collider.categoryBits = static_cast<std::uint16_t>(
                                std::clamp(categoryBits, 0, 65535));
                            markSceneDirty();
                        }
                        int maskBits = static_cast<int>(collider.maskBits);
                        if (ImGui::InputInt("Mask Bits", &maskBits))
                        {
                            collider.maskBits = static_cast<std::uint16_t>(
                                std::clamp(maskBits, 0, 65535));
                            markSceneDirty();
                        }

                        if (ImGui::SmallButton("Duplicate"))
                        {
                            Collider2D copy = collider;
                            copy.id = GenerateColliderId();
                            if (copy.id != 0) pendingDuplicate = std::move(copy);
                            else
                                SetEditorStatusMessage(context.statusMessage,
                                    "Collider ID space exhausted");
                        }
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Remove")) pendingRemoval = collider.id;
                        ImGui::TreePop();
                    }
                    ImGui::PopID();
                    if (pendingDuplicate.has_value() || pendingRemoval != 0) break;
                }

                if (pendingDuplicate.has_value())
                {
                    colliderSet->colliders.push_back(std::move(*pendingDuplicate));
                    markSceneDirty();
                }
                if (pendingRemoval != 0 && colliderSet->RemoveCollider(pendingRemoval))
                    markSceneDirty();
                if (colliderSet->colliders.empty())
                    ImGui::TextDisabled("No colliders. Add a Box or Circle collider.");
            }

            if (ImGui::Button("Add Component"))
                ImGui::OpenPopup("Add Component Popup");
            if (ImGui::BeginPopup("Add Component Popup"))
            {
                for (const auto& type : context.componentRegistry.GetRegisteredTypes())
                {
                    bool alreadyAdded = false;
                    for (const auto& component : entity->GetComponents())
                    {
                        const auto* existing = context.componentRegistry.Find(*component);
                        if (existing && existing->id == type.id) alreadyAdded = true;
                    }
                    ImGui::BeginDisabled(alreadyAdded);
                    if (ImGui::MenuItem(type.displayName.c_str()))
                    {
                        auto component = context.componentRegistry.Create(type.id);
                        if (component)
                        {
                            entity->AddComponent(std::move(component));
                            markSceneDirty();
                        }
                    }
                    ImGui::EndDisabled();
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();
            if (ImGui::Button("Delete Entity"))
            {
                const EntityId id = entity->GetId();
                (void)context.scene.DestroyEntity(id);
                selectedEntity = 0;
                context.selection.Clear();
                markSceneDirty();
            }
        }
        ImGui::EndDisabled();
    }
    ImGui::End();

}
} // namespace ember
