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
void EditorInspectorPanel::DrawMultiSelection(
    EditorContext& context,
    Scene& activeScene,
    const HelpCallback& openContextualHelp,
    const DirtyCallback& markSceneDirty,
    const EditCallback& trackInspectorEdit)
{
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
}
} // namespace ember
