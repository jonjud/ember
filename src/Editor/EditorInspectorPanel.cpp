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
            std::vector<Entity*> selectedEntities;
            selectedEntities.reserve(context.selection.Size());
            for (const EntityId id : context.selection.GetIds())
                if (Entity* selected = activeScene.FindEntity(id))
                    selectedEntities.push_back(selected);

            ImGui::Text("%zu entities selected", selectedEntities.size());
            if (selectedEntities.size() != context.selection.Size())
                ImGui::TextDisabled("Selection changed; missing Entities will be pruned.");
            if (!selectedEntities.empty())
            {
                const auto applyAll = [&selectedEntities](auto&& edit)
                {
                    for (Entity* selected : selectedEntities) edit(*selected);
                };
                const auto showMixed = [](bool mixed)
                {
                    if (mixed) ImGui::TextDisabled("Mixed");
                };

                const std::string& firstName = selectedEntities.front()->GetName();
                bool nameMixed = false;
                for (const Entity* selected : selectedEntities)
                    nameMixed = nameMixed || selected->GetName() != firstName;
                char sharedName[128]{};
                if (!nameMixed)
                    std::snprintf(sharedName, sizeof(sharedName), "%s", firstName.c_str());
                showMixed(nameMixed);
                if (nameMixed) ImGui::SameLine();
                if (ImGui::InputText("Name", sharedName, sizeof(sharedName)))
                {
                    const std::string name = sharedName;
                    applyAll([&name](Entity& selected) { selected.SetName(name); });
                    markSceneDirty();
                }

                bool active = selectedEntities.front()->IsActive();
                bool activeMixed = false;
                for (const Entity* selected : selectedEntities)
                    activeMixed = activeMixed || selected->IsActive() != active;
                showMixed(activeMixed);
                if (activeMixed) ImGui::SameLine();
                if (ImGui::Checkbox("Active", &active))
                {
                    applyAll([active](Entity& selected) { selected.SetActive(active); });
                    markSceneDirty();
                }

                ImGui::SeparatorText("Transform (Local)");
                Vector2 position = selectedEntities.front()->GetTransform().position;
                Vector2 scale = selectedEntities.front()->GetTransform().scale;
                float rotation = selectedEntities.front()->GetTransform().rotation;
                bool positionMixed = false, scaleMixed = false, rotationMixed = false;
                for (const Entity* selected : selectedEntities)
                {
                    const auto& value = selected->GetTransform();
                    positionMixed = positionMixed || value.position.x != position.x || value.position.y != position.y;
                    scaleMixed = scaleMixed || value.scale.x != scale.x || value.scale.y != scale.y;
                    rotationMixed = rotationMixed || value.rotation != rotation;
                }
                showMixed(positionMixed);
                if (positionMixed) ImGui::SameLine();
                const bool positionChanged = ImGui::DragFloat2("Position", &position.x, 0.1F);
                if (positionChanged) applyAll([position](Entity& selected) { selected.GetTransform().position = position; });
                trackInspectorEdit(positionChanged);
                showMixed(scaleMixed);
                if (scaleMixed) ImGui::SameLine();
                const bool scaleChanged = ImGui::DragFloat2("Scale", &scale.x, 0.01F);
                if (scaleChanged) applyAll([scale](Entity& selected) { selected.GetTransform().scale = scale; });
                trackInspectorEdit(scaleChanged);
                showMixed(rotationMixed);
                if (rotationMixed) ImGui::SameLine();
                const bool rotationChanged = ImGui::DragFloat("Rotation (rad)", &rotation, 0.01F);
                if (rotationChanged) applyAll([rotation](Entity& selected) { selected.GetTransform().rotation = rotation; });
                trackInspectorEdit(rotationChanged);

                ImGui::SeparatorText("Movement");
                bool movementEnabled = selectedEntities.front()->GetMovementComponent().enabled;
                float movementSpeed = selectedEntities.front()->GetMovementComponent().speed;
                bool movementEnabledMixed = false, movementSpeedMixed = false;
                for (const Entity* selected : selectedEntities)
                {
                    const auto& value = selected->GetMovementComponent();
                    movementEnabledMixed = movementEnabledMixed || value.enabled != movementEnabled;
                    movementSpeedMixed = movementSpeedMixed || value.speed != movementSpeed;
                }
                showMixed(movementEnabledMixed);
                if (movementEnabledMixed) ImGui::SameLine();
                if (ImGui::Checkbox("Enable keyboard movement", &movementEnabled))
                {
                    applyAll([movementEnabled](Entity& selected) {
                        selected.GetMovementComponent().enabled = movementEnabled;
                    });
                    markSceneDirty();
                }
                showMixed(movementSpeedMixed);
                if (movementSpeedMixed) ImGui::SameLine();
                const bool movementSpeedChanged = ImGui::DragFloat("Movement speed", &movementSpeed, 1.0F, 0.0F, 2000.0F);
                if (movementSpeedChanged) applyAll([movementSpeed](Entity& selected) {
                    selected.GetMovementComponent().speed = movementSpeed;
                });
                trackInspectorEdit(movementSpeedChanged);

                ImGui::SeparatorText("Renderer");
                bool visible = selectedEntities.front()->GetRenderComponent().visible;
                Vector2 renderSize = selectedEntities.front()->GetRenderComponent().size;
                int tint[4]{
                    selectedEntities.front()->GetRenderComponent().red,
                    selectedEntities.front()->GetRenderComponent().green,
                    selectedEntities.front()->GetRenderComponent().blue,
                    selectedEntities.front()->GetRenderComponent().alpha
                };
                int sortingOrder = selectedEntities.front()->GetRenderComponent().sortingOrder;
                bool flipX = selectedEntities.front()->GetRenderComponent().flipX;
                bool flipY = selectedEntities.front()->GetRenderComponent().flipY;
                Vector2 pivot = selectedEntities.front()->GetRenderComponent().pivot;
                bool visibleMixed = false, sizeMixed = false, tintMixed = false;
                bool sortingMixed = false, flipXMixed = false, flipYMixed = false, pivotMixed = false;
                for (const Entity* selected : selectedEntities)
                {
                    const auto& value = selected->GetRenderComponent();
                    visibleMixed = visibleMixed || value.visible != visible;
                    sizeMixed = sizeMixed || value.size.x != renderSize.x || value.size.y != renderSize.y;
                    tintMixed = tintMixed || value.red != tint[0] || value.green != tint[1] ||
                        value.blue != tint[2] || value.alpha != tint[3];
                    sortingMixed = sortingMixed || value.sortingOrder != sortingOrder;
                    flipXMixed = flipXMixed || value.flipX != flipX;
                    flipYMixed = flipYMixed || value.flipY != flipY;
                    pivotMixed = pivotMixed || value.pivot.x != pivot.x || value.pivot.y != pivot.y;
                }
                showMixed(visibleMixed);
                if (visibleMixed) ImGui::SameLine();
                if (ImGui::Checkbox("Visible", &visible))
                {
                    applyAll([visible](Entity& selected) { selected.GetRenderComponent().visible = visible; });
                    markSceneDirty();
                }
                showMixed(sizeMixed);
                if (sizeMixed) ImGui::SameLine();
                const bool renderSizeChanged = ImGui::DragFloat2("Size", &renderSize.x, 0.5F, 0.0F, 4096.0F);
                if (renderSizeChanged) applyAll([renderSize](Entity& selected) { selected.GetRenderComponent().size = renderSize; });
                trackInspectorEdit(renderSizeChanged);
                showMixed(tintMixed);
                if (tintMixed) ImGui::SameLine();
                if (ImGui::InputInt4("Tint RGBA", tint))
                {
                    const int red = std::clamp(tint[0], 0, 255);
                    const int green = std::clamp(tint[1], 0, 255);
                    const int blue = std::clamp(tint[2], 0, 255);
                    const int alpha = std::clamp(tint[3], 0, 255);
                    applyAll([red, green, blue, alpha](Entity& selected) {
                        auto& render = selected.GetRenderComponent();
                        render.red = static_cast<std::uint8_t>(red);
                        render.green = static_cast<std::uint8_t>(green);
                        render.blue = static_cast<std::uint8_t>(blue);
                        render.alpha = static_cast<std::uint8_t>(alpha);
                    });
                    markSceneDirty();
                }
                showMixed(sortingMixed);
                if (sortingMixed) ImGui::SameLine();
                if (ImGui::DragInt("Sorting Order", &sortingOrder))
                {
                    applyAll([sortingOrder](Entity& selected) { selected.GetRenderComponent().sortingOrder = sortingOrder; });
                    markSceneDirty();
                }
                showMixed(flipXMixed);
                if (flipXMixed) ImGui::SameLine();
                if (ImGui::Checkbox("Flip X", &flipX))
                {
                    applyAll([flipX](Entity& selected) { selected.GetRenderComponent().flipX = flipX; });
                    markSceneDirty();
                }
                showMixed(flipYMixed);
                if (flipYMixed) ImGui::SameLine();
                if (ImGui::Checkbox("Flip Y", &flipY))
                {
                    applyAll([flipY](Entity& selected) { selected.GetRenderComponent().flipY = flipY; });
                    markSceneDirty();
                }
                showMixed(pivotMixed);
                if (pivotMixed) ImGui::SameLine();
                if (ImGui::DragFloat2("Physics Pivot", &pivot.x, 0.01F, 0.0F, 1.0F))
                {
                    pivot.x = std::clamp(pivot.x, 0.0F, 1.0F);
                    pivot.y = std::clamp(pivot.y, 0.0F, 1.0F);
                    applyAll([pivot](Entity& selected) {
                        auto& render = selected.GetRenderComponent();
                        render.pivot = pivot;
                        render.legacyPivot = false;
                    });
                    markSceneDirty();
                }

                ImGui::SeparatorText("Components on Selection");
                const auto registeredTypes = context.componentRegistry.GetRegisteredTypes();
                for (const auto& type : registeredTypes)
                {
                    std::vector<Component*> matchingComponents;
                    matchingComponents.reserve(selectedEntities.size());
                    for (Entity* selected : selectedEntities)
                    {
                        Component* match = nullptr;
                        for (const auto& candidate : selected->GetComponents())
                        {
                            const auto* candidateType = context.componentRegistry.Find(*candidate);
                            if (candidateType != nullptr && candidateType->id == type.id)
                            {
                                match = candidate.get();
                                break;
                            }
                        }
                        if (match != nullptr) matchingComponents.push_back(match);
                    }
                    const std::size_t presentCount = matchingComponents.size();
                    if (presentCount == 0) continue;

                    ImGui::PushID(type.id.c_str());
                    ImGui::Text("%s (%zu/%zu)", type.displayName.c_str(),
                        presentCount, selectedEntities.size());
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Help")) openContextualHelp(DocumentationTopicForComponent(type.id));
                    if (presentCount < selectedEntities.size())
                    {
                        ImGui::SameLine();
                        if (ImGui::SmallButton("Add to Missing"))
                        {
                            if (editor::AddComponentToEntities(selectedEntities, context.componentRegistry, type.id))
                                markSceneDirty();
                        }
                    }
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Remove from Selection"))
                    {
                        if (editor::RemoveComponentFromEntities(selectedEntities, context.componentRegistry, type.id))
                            markSceneDirty();
                        ImGui::PopID();
                        continue;
                    }

                    if (presentCount == selectedEntities.size() && ImGui::TreeNode("Properties"))
                    {
                        const auto* properties = context.componentRegistry.FindProperties(*matchingComponents.front());
                        if (properties != nullptr)
                        {
                            for (const auto& property : *properties)
                            {
                                std::vector<nlohmann::json> values;
                                values.reserve(matchingComponents.size());
                                for (const Component* match : matchingComponents)
                                    values.push_back(property.get(*match));
                                const bool mixed = editor::HasMixedValues(values);
                                ImGui::PushID(property.id.c_str());
                                if (ImGui::SmallButton("?")) openContextualHelp(DocumentationTopicForComponent(type.id));
                                if (ImGui::IsItemHovered()) ImGui::SetTooltip("Help: %s", property.displayName.c_str());
                                ImGui::SameLine();
                                switch (property.type)
                                {
                                case ComponentPropertyType::Boolean:
                                {
                                    bool editedValue = values.front().get<bool>();
                                    showMixed(mixed);
                                    if (mixed) ImGui::SameLine();
                                    if (ImGui::Checkbox(property.displayName.c_str(), &editedValue))
                                    {
                                        if (editor::ApplyComponentPropertyAtomically(
                                            matchingComponents, property, nlohmann::json(editedValue)))
                                            markSceneDirty();
                                    }
                                    break;
                                }
                                case ComponentPropertyType::Integer:
                                {
                                    int editedValue = values.front().get<int>();
                                    showMixed(mixed);
                                    if (mixed) ImGui::SameLine();
                                    const bool changed = ImGui::DragInt(property.displayName.c_str(), &editedValue);
                                    const bool applied = changed && editor::ApplyComponentPropertyAtomically(
                                        matchingComponents, property, nlohmann::json(editedValue));
                                    trackInspectorEdit(applied);
                                    break;
                                }
                                case ComponentPropertyType::Float:
                                {
                                    float editedValue = values.front().get<float>();
                                    showMixed(mixed);
                                    if (mixed) ImGui::SameLine();
                                    const bool changed = ImGui::DragFloat(property.displayName.c_str(), &editedValue, 0.05F);
                                    const bool applied = changed && editor::ApplyComponentPropertyAtomically(
                                        matchingComponents, property, nlohmann::json(editedValue));
                                    trackInspectorEdit(applied);
                                    break;
                                }
                                case ComponentPropertyType::String:
                                {
                                    const std::string current = values.front().get<std::string>();
                                    if (property.id == "audio_asset_id" || property.id == "script_asset_id")
                                    {
                                        const AssetType requiredType = property.id == "audio_asset_id"
                                            ? AssetType::Audio : AssetType::Script;
                                        const AssetMetadata* currentAsset = context.assetRegistry.Find(current);
                                        std::string preview = mixed ? "Multiple values" :
                                            (current.empty() ? "None" :
                                                (currentAsset != nullptr && currentAsset->type == requiredType
                                                    ? currentAsset->source.generic_string()
                                                    : std::string("Missing asset: ") + current));
                                        if (ImGui::BeginCombo(property.displayName.c_str(), preview.c_str()))
                                        {
                                            const auto applyAsset = [&](const std::string& assetId)
                                            {
                                                if (editor::ApplyComponentPropertyAtomically(
                                                    matchingComponents, property, nlohmann::json(assetId)))
                                                    markSceneDirty();
                                            };
                                            if (ImGui::Selectable("None", !mixed && current.empty()))
                                                applyAsset({});
                                            std::vector<const AssetMetadata*> candidates;
                                            for (const auto& [assetId, metadata] : context.assetRegistry.GetAssets())
                                            {
                                                (void)assetId;
                                                if (metadata.type != requiredType) continue;
                                                const auto assetPath = context.assetRegistry.GetDirectory().Resolve(metadata.source);
                                                std::error_code pathError;
                                                if (!assetPath ||
                                                    (requiredType == AssetType::Script
                                                        ? !std::filesystem::is_regular_file(*assetPath, pathError)
                                                        : !std::filesystem::exists(*assetPath, pathError)) ||
                                                    pathError)
                                                    continue;
                                                candidates.push_back(&metadata);
                                            }
                                            std::sort(candidates.begin(), candidates.end(),
                                                [](const AssetMetadata* left, const AssetMetadata* right)
                                                {
                                                    return left->source.generic_string() < right->source.generic_string();
                                                });
                                            for (const AssetMetadata* metadata : candidates)
                                            {
                                                std::string label = metadata->source.generic_string();
                                                if (requiredType == AssetType::Audio)
                                                    label += " (" + metadata->assetId + ")";
                                                else
                                                    label += " [" + (metadata->scriptLanguage.empty()
                                                        ? std::string("Unassigned") : metadata->scriptLanguage) + "]";
                                                label += "##" + metadata->assetId;
                                                if (ImGui::Selectable(label.c_str(),
                                                    !mixed && metadata->assetId == current))
                                                    applyAsset(metadata->assetId);
                                            }
                                            ImGui::EndCombo();
                                        }
                                        ImGui::TextDisabled("Choose an imported %s asset for every selected Entity.",
                                            requiredType == AssetType::Audio ? "Audio" : "Script");
                                    }
                                    else
                                    {
                                        char editedValue[4097]{};
                                        if (!mixed) std::snprintf(editedValue, sizeof(editedValue), "%s", current.c_str());
                                        showMixed(mixed);
                                        if (mixed) ImGui::SameLine();
                                        if (ImGui::InputText(property.displayName.c_str(), editedValue, sizeof(editedValue)))
                                        {
                                            if (editor::ApplyComponentPropertyAtomically(
                                                matchingComponents, property, nlohmann::json(std::string(editedValue))))
                                                markSceneDirty();
                                        }
                                    }
                                    break;
                                }
                                case ComponentPropertyType::Vector2:
                                {
                                    float editedValue[2]{
                                        values.front().at(0).get<float>(), values.front().at(1).get<float>()};
                                    showMixed(mixed);
                                    if (mixed) ImGui::SameLine();
                                    const bool changed = ImGui::DragFloat2(property.displayName.c_str(), editedValue, 0.05F);
                                    const bool applied = changed && editor::ApplyComponentPropertyAtomically(
                                        matchingComponents, property,
                                        nlohmann::json::array({editedValue[0], editedValue[1]}));
                                    trackInspectorEdit(applied);
                                    break;
                                }
                                case ComponentPropertyType::Enumeration:
                                {
                                    const int current = values.front().get<int>();
                                    const char* preview = mixed ? "Mixed" : "Unknown";
                                    if (!mixed)
                                        for (const auto& option : property.enumValues)
                                            if (option.first == current) preview = option.second.c_str();
                                    if (ImGui::BeginCombo(property.displayName.c_str(), preview))
                                    {
                                        for (const auto& option : property.enumValues)
                                            if (ImGui::Selectable(option.second.c_str(), !mixed && option.first == current) &&
                                                editor::ApplyComponentPropertyAtomically(
                                                    matchingComponents, property, nlohmann::json(option.first)))
                                                markSceneDirty();
                                        ImGui::EndCombo();
                                    }
                                    break;
                                }
                                case ComponentPropertyType::EntityReference:
                                {
                                    const EntityId current = values.front().get<EntityId>();
                                    const char* preview = mixed ? "Mixed" : "None";
                                    if (!mixed && current != 0)
                                    {
                                        const Entity* target = activeScene.FindEntity(current);
                                        if (target != nullptr) preview = target->GetName().c_str();
                                    }
                                    if (ImGui::BeginCombo(property.displayName.c_str(), preview))
                                    {
                                        if (ImGui::Selectable("None", !mixed && current == 0) &&
                                            editor::ApplyComponentPropertyAtomically(
                                                matchingComponents, property, nlohmann::json(std::uint64_t{0})))
                                            markSceneDirty();
                                        for (const EntityId candidateId : activeScene.GetEntityIds())
                                        {
                                            const Entity* candidate = activeScene.FindEntity(candidateId);
                                            if (candidate == nullptr) continue;
                                            const std::string label = candidate->GetName() +
                                                " (#" + std::to_string(candidateId) + ")";
                                            if (ImGui::Selectable(label.c_str(), !mixed && candidateId == current) &&
                                                editor::ApplyComponentPropertyAtomically(
                                                    matchingComponents, property, nlohmann::json(candidateId)))
                                                markSceneDirty();
                                        }
                                        ImGui::EndCombo();
                                    }
                                    break;
                                }
                                }
                                ImGui::PopID();
                            }
                        }
                        ImGui::TreePop();
                    }
                    else if (presentCount < selectedEntities.size())
                    {
                        ImGui::TextDisabled("Add this Component to the missing Entities to edit shared properties.");
                    }
                    ImGui::PopID();
                }
                ImGui::TextDisabled("Registered Components can be added to missing Entities or removed from the selection.");
            }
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
                                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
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
