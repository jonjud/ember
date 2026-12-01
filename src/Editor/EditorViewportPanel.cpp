#include "Editor/EditorViewportPanel.hpp"

#include "Engine/Physics/PhysicsComponents2D.hpp"
#include "Engine/Scene/AnimationComponents2D.hpp"
#include "Engine/Scene/AudioComponents2D.hpp"
#include "Engine/UI/UILayout2D.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <imgui.h>

namespace ember
{
namespace
{
ImVec4 ToImVec4(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}

ImU32 ToImU32(const EditorColor& color)
{
    return ImGui::ColorConvertFloat4ToU32(ToImVec4(color));
}

float SnapValue(float value, float increment)
{
    return increment > 0.0F ? std::round(value / increment) * increment : value;
}

Vector2 GetEditorRenderPivotWorld(
    const Transform2D& transform, const RenderComponent2D& render)
{
    if (!render.visible && render.textureAssetId.empty()) return transform.position;
    const Vector2 pivot = render.legacyPivot
        ? Vector2{0.5F, 0.5F} : render.pivot;
    const Vector2 offset{
        render.size.x * transform.scale.x * pivot.x,
        render.size.y * transform.scale.y * pivot.y
    };
    const float cosine = std::cos(transform.rotation);
    const float sine = std::sin(transform.rotation);
    return {
        transform.position.x + offset.x * cosine - offset.y * sine,
        transform.position.y + offset.x * sine + offset.y * cosine
    };
}
} // namespace

void EditorViewportPanel::Draw(EditorContext& context, EditorViewportState& state)
{
    auto& m_assetRegistry = context.assetRegistry;
    auto& m_projectConfiguration = context.projectConfiguration;
    auto& m_entitySelection = context.selection;
    auto& m_statusMessage = context.statusMessage;
    auto& m_isPlaying = context.isPlaying;
    auto& m_dragEntityId = state.dragEntityId;
    auto& m_dragGizmoAxis = state.dragGizmoAxis;
    auto& m_dragGizmoAxisIndex = state.dragGizmoAxisIndex;
    auto& m_dragStartMouseWorld = state.dragStartMouseWorld;
    auto& m_dragStartEntityPosition = state.dragStartEntityPosition;
    auto& m_dragStartEntityRotation = state.dragStartEntityRotation;
    auto& m_dragStartEntityScale = state.dragStartEntityScale;
    auto& m_dragStartMouseAngle = state.dragStartMouseAngle;
    auto& m_draggingGizmoAxis = state.draggingGizmoAxis;
    auto& m_draggingRotationGizmo = state.draggingRotationGizmo;
    auto& m_draggingScaleGizmo = state.draggingScaleGizmo;
    auto& m_gizmoLocalSpace = state.gizmoLocalSpace;
    auto& m_gizmoMode = state.gizmoMode;
    auto& m_positionSnap = state.positionSnap;
    auto& m_rotationSnapDegrees = state.rotationSnapDegrees;
    auto& m_scaleSnap = state.scaleSnap;
    auto& m_sceneDirty = state.sceneDirty;
    auto& m_selectedEntity = state.selectedEntity;
    auto& m_showPhysicsDebugOverlay = state.showPhysicsDebugOverlay;
    auto& m_snapTransforms = state.snapTransforms;
    auto& m_uiInputRouter = state.uiInputRouter;
    auto& m_viewportCamera = state.camera;
    auto& m_viewportTransformChanged = state.viewportTransformChanged;
    const EditorThemePalette& palette = context.themePalette;
    ImGui::SetNextWindowPos(ImVec2(280.0F, 24.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(800.0F, 620.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("2D Viewport"))
    {
        Scene& activeScene = context.scene;
        activeScene.SetPhysicsInterpolationEnabled(m_projectConfiguration.physicsInterpolationEnabled);
        if (m_isPlaying)
        {
            ImGui::TextColored(ToImVec4(context.themePalette.success),
                "PLAY MODE - isolated scene preview | UI input active");
        }
        ImGui::TextDisabled("Middle-drag: pan | Wheel: zoom | Click: select");
        ImGui::SameLine();
        if (ImGui::SmallButton(m_gizmoMode == EditorGizmoMode::Move ? "[Move]" : "Move")) m_gizmoMode = EditorGizmoMode::Move;
        ImGui::SameLine();
        if (ImGui::SmallButton(m_gizmoMode == EditorGizmoMode::Rotate ? "[Rotate]" : "Rotate")) m_gizmoMode = EditorGizmoMode::Rotate;
        ImGui::SameLine();
        if (ImGui::SmallButton(m_gizmoMode == EditorGizmoMode::Scale ? "[Scale]" : "Scale")) m_gizmoMode = EditorGizmoMode::Scale;
        ImGui::SameLine();
        ImGui::Checkbox("Local", &m_gizmoLocalSpace);
        ImGui::SameLine();
        ImGui::Checkbox("Snap", &m_snapTransforms);
        if (m_snapTransforms)
        {
            ImGui::SameLine();
            if (m_gizmoMode == EditorGizmoMode::Move)
            {
                ImGui::SetNextItemWidth(72.0F);
                ImGui::DragFloat("##PositionSnap", &m_positionSnap, 1.0F, 0.1F, 256.0F, "%.1f");
                ImGui::SameLine();
                ImGui::TextDisabled("units");
            }
            else if (m_gizmoMode == EditorGizmoMode::Rotate)
            {
                ImGui::SetNextItemWidth(72.0F);
                ImGui::DragFloat("##RotationSnap", &m_rotationSnapDegrees, 1.0F, 1.0F, 180.0F, "%.0f");
                ImGui::SameLine();
                ImGui::TextDisabled("deg");
            }
            else
            {
                ImGui::SetNextItemWidth(72.0F);
                ImGui::DragFloat("##ScaleSnap", &m_scaleSnap, 0.01F, 0.01F, 2.0F, "%.2f");
                ImGui::SameLine();
                ImGui::TextDisabled("scale");
            }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Reset View"))
        {
            m_viewportCamera.SetPosition({0.0F, 0.0F});
            m_viewportCamera.SetZoom(1.0F);
            m_viewportCamera.SetRotation(0.0F);
        }
        ImGui::SameLine();
        ImGui::Checkbox("Physics", &m_showPhysicsDebugOverlay);
        ImGui::SameLine();
        ImGui::Text("Zoom: %.0f%%", m_viewportCamera.GetZoom() * 100.0F);

        ImVec2 canvasSize = ImGui::GetContentRegionAvail();
        canvasSize.x = std::max(canvasSize.x, 64.0F);
        canvasSize.y = std::max(canvasSize.y, 64.0F);
        ImGui::InvisibleButton("##EMBERViewportCanvas", canvasSize,
            ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle);

        const ImVec2 canvasMin = ImGui::GetItemRectMin();
        const ImVec2 canvasMax = ImGui::GetItemRectMax();
        const bool hovered = ImGui::IsItemHovered();
        const ImVec2 viewportSize{canvasMax.x - canvasMin.x, canvasMax.y - canvasMin.y};
        m_viewportCamera.SetViewportSize(viewportSize.x, viewportSize.y);

        if (hovered && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
        {
            const ImVec2 delta = ImGui::GetIO().MouseDelta;
            const Vector2 cameraPosition = m_viewportCamera.GetPosition();
            const float zoom = m_viewportCamera.GetZoom();
            m_viewportCamera.SetPosition({
                cameraPosition.x - delta.x / zoom,
                cameraPosition.y - delta.y / zoom
            });
        }

        if (hovered && ImGui::GetIO().MouseWheel != 0.0F)
        {
            const float nextZoom = std::clamp(
                m_viewportCamera.GetZoom() * (ImGui::GetIO().MouseWheel > 0.0F ? 1.1F : 0.9F),
                0.1F, 8.0F);
            m_viewportCamera.SetZoom(nextZoom);
        }

        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const auto screenToWorld = [&](const ImVec2& screenPosition)
        {
            const Vector2 screenOffset{
                screenPosition.x - canvasMin.x - viewportSize.x * 0.5F,
                screenPosition.y - canvasMin.y - viewportSize.y * 0.5F
            };
            const float inverseZoom = 1.0F / m_viewportCamera.GetZoom();
            const float cosine = std::cos(m_viewportCamera.GetRotation());
            const float sine = std::sin(m_viewportCamera.GetRotation());
            const Vector2 worldOffset{
                (screenOffset.x * cosine - screenOffset.y * sine) * inverseZoom,
                (screenOffset.x * sine + screenOffset.y * cosine) * inverseZoom
            };
            return m_viewportCamera.GetPosition() + worldOffset;
        };
        const Vector2 worldMouse = screenToWorld(mouse);

        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            EntityId gizmoEntity = 0;
            Vector2 gizmoAxis{};
            bool rotationHandle = false;
            bool scaleHandle = false;
            float bestHandleDistance = 12.0F;
            if (!m_isPlaying && m_selectedEntity != 0)
            {
                if (const Entity* selected = activeScene.FindEntity(m_selectedEntity))
                {
                    const auto transform = activeScene.GetWorldTransform(selected->GetId()).value_or(selected->GetTransform());
                    const auto& render = selected->GetRenderComponent();
                    const Vector2 origin = GetEditorRenderPivotWorld(transform, render);
                    const Vector2 originScreenWorld = m_viewportCamera.WorldToScreen(origin);
                    const ImVec2 originScreen{
                        canvasMin.x + originScreenWorld.x,
                        canvasMin.y + originScreenWorld.y
                    };
                    const float axisLength = 80.0F / m_viewportCamera.GetZoom();
                    const float axisCosine = m_gizmoLocalSpace ? std::cos(transform.rotation) : 1.0F;
                    const float axisSine = m_gizmoLocalSpace ? std::sin(transform.rotation) : 0.0F;
                    const Vector2 axes[2]{
                        {axisCosine, axisSine}, {-axisSine, axisCosine}
                    };
                    const Vector2 xEndWorld = origin + axes[0] * axisLength;
                    const Vector2 yEndWorld = origin + axes[1] * axisLength;
                    const Vector2 xScreenWorld = m_viewportCamera.WorldToScreen(xEndWorld);
                    const Vector2 yScreenWorld = m_viewportCamera.WorldToScreen(yEndWorld);
                    const ImVec2 ends[2]{
                        ImVec2{canvasMin.x + xScreenWorld.x, canvasMin.y + xScreenWorld.y},
                        ImVec2{canvasMin.x + yScreenWorld.x, canvasMin.y + yScreenWorld.y}
                    };
                    const ImVec2 start = ImGui::GetIO().MousePos;
                    if (m_gizmoMode == EditorGizmoMode::Rotate)
                    {
                        const float dx = start.x - originScreen.x;
                        const float dy = start.y - originScreen.y;
                        const float ringDistance = std::abs(std::sqrt(dx * dx + dy * dy) - 58.0F);
                        if (ringDistance < bestHandleDistance)
                        {
                            bestHandleDistance = ringDistance;
                            gizmoEntity = selected->GetId();
                            rotationHandle = true;
                        }
                    }
                    else if (m_gizmoMode == EditorGizmoMode::Scale)
                    {
                        for (int i = 0; i < 2; ++i)
                        {
                            const float dx = start.x - ends[i].x;
                            const float dy = start.y - ends[i].y;
                            const float distance = std::sqrt(dx * dx + dy * dy);
                            if (distance < bestHandleDistance)
                            {
                                bestHandleDistance = distance;
                                gizmoEntity = selected->GetId();
                                gizmoAxis = axes[i];
                                m_dragGizmoAxisIndex = i;
                                scaleHandle = true;
                            }
                        }
                    }
                    else
                    {
                        const ImVec2 points[2]{ends[0], ends[1]};
                        for (int i = 0; i < 2; ++i)
                        {
                            const ImVec2 segment{points[i].x - originScreen.x, points[i].y - originScreen.y};
                            const ImVec2 relative{start.x - originScreen.x, start.y - originScreen.y};
                            const float lengthSquared = segment.x * segment.x + segment.y * segment.y;
                            const float t = lengthSquared > 0.0F
                                ? std::clamp((relative.x * segment.x + relative.y * segment.y) / lengthSquared, 0.0F, 1.0F)
                                : 0.0F;
                            const float dx = start.x - (originScreen.x + segment.x * t);
                            const float dy = start.y - (originScreen.y + segment.y * t);
                            const float distance = std::sqrt(dx * dx + dy * dy);
                            if (distance < bestHandleDistance)
                            {
                                bestHandleDistance = distance;
                                gizmoEntity = selected->GetId();
                                gizmoAxis = axes[i];
                                m_dragGizmoAxisIndex = i;
                            }
                        }
                    }
                }
            }

            state.commitViewportTransformHistory();
            m_dragEntityId = 0;
            m_draggingGizmoAxis = false;
            m_draggingRotationGizmo = false;
            m_draggingScaleGizmo = false;
            if (gizmoEntity != 0)
            {
                m_dragEntityId = gizmoEntity;
                m_draggingRotationGizmo = rotationHandle;
                m_draggingScaleGizmo = scaleHandle;
                m_draggingGizmoAxis = !rotationHandle && !scaleHandle;
                m_dragGizmoAxis = gizmoAxis;
                m_dragStartMouseWorld = worldMouse;
                if (const Entity* entity = activeScene.FindEntity(gizmoEntity))
                {
                    const auto transform = activeScene.GetWorldTransform(entity->GetId()).value_or(entity->GetTransform());
                    m_dragStartEntityPosition = transform.position;
                    m_dragStartEntityRotation = transform.rotation;
                    m_dragStartEntityScale = transform.scale;
                    const auto& render = entity->GetRenderComponent();
                    const Vector2 pivot = GetEditorRenderPivotWorld(transform, render);
                    const Vector2 mouseOffset = worldMouse - pivot;
                    m_dragStartMouseAngle = std::atan2(mouseOffset.y, mouseOffset.x);
                }
            }
            else
            {
                EntityId hitEntity = 0;
                activeScene.ForEachEntity([&](const Entity& entity)
                {
                    const auto& render = entity.GetRenderComponent();
                    if (!entity.IsActive() || !render.visible) return;

                    const auto transform = activeScene.GetWorldTransform(entity.GetId()).value_or(entity.GetTransform());
                    const Vector2 scaledSize{
                        render.size.x * transform.scale.x,
                        render.size.y * transform.scale.y
                    };
                    const Vector2 pivot = GetEditorRenderPivotWorld(transform, render);
                    const Vector2 normalizedPivot = render.legacyPivot
                        ? Vector2{0.5F, 0.5F} : render.pivot;
                    const float cosine = std::cos(transform.rotation);
                    const float sine = std::sin(transform.rotation);
                    const Vector2 offset = worldMouse - pivot;
                    const Vector2 localPoint{
                        offset.x * cosine + offset.y * sine,
                        -offset.x * sine + offset.y * cosine
                    };
                    const float left = -scaledSize.x * normalizedPivot.x;
                    const float right = scaledSize.x * (1.0F - normalizedPivot.x);
                    const float top = -scaledSize.y * normalizedPivot.y;
                    const float bottom = scaledSize.y * (1.0F - normalizedPivot.y);
                    if (localPoint.x >= std::min(left, right) && localPoint.x <= std::max(left, right) &&
                        localPoint.y >= std::min(top, bottom) && localPoint.y <= std::max(top, bottom))
                        hitEntity = entity.GetId();
                });
                if (hitEntity != 0) m_entitySelection.SelectOnly(hitEntity);
                else m_entitySelection.Clear();
                m_selectedEntity = m_entitySelection.Primary();
                if (!m_isPlaying && hitEntity != 0)
                {
                    if (Entity* entity = activeScene.FindEntity(hitEntity))
                    {
                        m_dragEntityId = hitEntity;
                        m_dragStartMouseWorld = worldMouse;
                        m_dragStartEntityPosition = activeScene.GetWorldTransform(entity->GetId()).value_or(entity->GetTransform()).position;
                    }
                }
            }
        }

        if (!m_isPlaying && m_dragEntityId != 0 &&
            ImGui::IsMouseDragging(ImGuiMouseButton_Left))
        {
            if (Entity* entity = activeScene.FindEntity(m_dragEntityId))
            {
                const Vector2 movement = worldMouse - m_dragStartMouseWorld;
                Transform2D transform = activeScene.GetWorldTransform(entity->GetId()).value_or(entity->GetTransform());
                if (m_draggingRotationGizmo)
                {
                    const auto& render = entity->GetRenderComponent();
                    const Vector2 pivot = GetEditorRenderPivotWorld(transform, render);
                    const Vector2 mouseOffset = worldMouse - pivot;
                    const float currentAngle = std::atan2(mouseOffset.y, mouseOffset.x);
                    const float angleDelta = std::atan2(
                        std::sin(currentAngle - m_dragStartMouseAngle),
                        std::cos(currentAngle - m_dragStartMouseAngle));
                    const float candidate = m_dragStartEntityRotation + angleDelta;
                    if (m_snapTransforms)
                    {
                        constexpr float radiansPerDegree = 0.017453292519943295F;
                        const float step = m_rotationSnapDegrees * radiansPerDegree;
                        transform.rotation = SnapValue(candidate, step);
                    }
                    else
                    {
                        transform.rotation = candidate;
                    }
                }
                else if (m_draggingScaleGizmo)
                {
                    const auto& render = entity->GetRenderComponent();
                    const float distance = movement.x * m_dragGizmoAxis.x +
                        movement.y * m_dragGizmoAxis.y;
                    const float baseSize = m_dragGizmoAxisIndex == 0 ? render.size.x : render.size.y;
                    if (std::abs(baseSize) > 0.0001F)
                    {
                        const float startScale = m_dragGizmoAxisIndex == 0
                            ? m_dragStartEntityScale.x : m_dragStartEntityScale.y;
                        const float candidate = startScale + distance / baseSize;
                        const float nextScale = std::max(0.01F,
                            m_snapTransforms ? SnapValue(candidate, m_scaleSnap) : candidate);
                        if (m_dragGizmoAxisIndex == 0) transform.scale.x = nextScale;
                        else transform.scale.y = nextScale;
                    }
                }
                else if (m_draggingGizmoAxis)
                {
                    const float distance = movement.x * m_dragGizmoAxis.x +
                        movement.y * m_dragGizmoAxis.y;
                    transform.position = m_dragStartEntityPosition +
                        Vector2{m_dragGizmoAxis.x * distance, m_dragGizmoAxis.y * distance};
                    if (m_snapTransforms)
                    {
                        transform.position.x = SnapValue(transform.position.x, m_positionSnap);
                        transform.position.y = SnapValue(transform.position.y, m_positionSnap);
                    }
                }
                else
                {
                    transform.position = m_dragStartEntityPosition + movement;
                    if (m_snapTransforms)
                    {
                        transform.position.x = SnapValue(transform.position.x, m_positionSnap);
                        transform.position.y = SnapValue(transform.position.y, m_positionSnap);
                    }
                }

                const bool transformApplied = activeScene.SetWorldTransform(entity->GetId(), transform);
                const auto current = activeScene.GetWorldTransform(entity->GetId()).value_or(transform);
                if (transformApplied && (current.position.x != m_dragStartEntityPosition.x ||
                    current.position.y != m_dragStartEntityPosition.y ||
                    current.rotation != m_dragStartEntityRotation ||
                    current.scale.x != m_dragStartEntityScale.x ||
                    current.scale.y != m_dragStartEntityScale.y))
                {
                    m_viewportTransformChanged = true;
                    m_sceneDirty = true;
                }
            }
            else
            {
                m_dragEntityId = 0;
                m_draggingGizmoAxis = false;
                m_draggingRotationGizmo = false;
                m_draggingScaleGizmo = false;
                state.commitViewportTransformHistory();
            }
        }

        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        {
            m_dragEntityId = 0;
            m_draggingGizmoAxis = false;
            m_draggingRotationGizmo = false;
            m_draggingScaleGizmo = false;
            state.commitViewportTransformHistory();
        }

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->PushClipRect(canvasMin, canvasMax, true);
        drawList->AddRectFilled(canvasMin, canvasMax, ToImU32(palette.canvasBackground));

        const float zoom = m_viewportCamera.GetZoom();
        const Vector2 cameraPosition = m_viewportCamera.GetPosition();
        float gridStep = 64.0F;
        if (gridStep * zoom < 16.0F)
        {
            gridStep *= std::ceil(16.0F / (gridStep * zoom));
        }
        const float halfWorldWidth = viewportSize.x * 0.5F / zoom;
        const float halfWorldHeight = viewportSize.y * 0.5F / zoom;
        const float left = cameraPosition.x - halfWorldWidth;
        const float right = cameraPosition.x + halfWorldWidth;
        const float top = cameraPosition.y - halfWorldHeight;
        const float bottom = cameraPosition.y + halfWorldHeight;
        const auto toCanvas = [&](const Vector2& world)
        {
            const Vector2 screen = m_viewportCamera.WorldToScreen(world);
            return ImVec2(canvasMin.x + screen.x, canvasMin.y + screen.y);
        };

        const float firstGridX = std::floor(left / gridStep) * gridStep;
        for (float x = firstGridX; x <= right && x - firstGridX < gridStep * 1000.0F; x += gridStep)
        {
            const ImVec2 a = toCanvas({x, top});
            const ImVec2 b = toCanvas({x, bottom});
            drawList->AddLine(a, b, ToImU32(palette.viewportGrid));
        }
        const float firstGridY = std::floor(top / gridStep) * gridStep;
        for (float y = firstGridY; y <= bottom && y - firstGridY < gridStep * 1000.0F; y += gridStep)
        {
            const ImVec2 a = toCanvas({left, y});
            const ImVec2 b = toCanvas({right, y});
            drawList->AddLine(a, b, ToImU32(palette.viewportGrid));
        }
        drawList->AddLine(toCanvas({0.0F, top}), toCanvas({0.0F, bottom}), ToImU32(palette.viewportAxis), 1.5F);
        drawList->AddLine(toCanvas({left, 0.0F}), toCanvas({right, 0.0F}), ToImU32(palette.viewportAxis), 1.5F);

        std::vector<const Entity*> renderEntities;
        activeScene.ForEachEntity([&renderEntities](const Entity& entity)
        {
            if (entity.IsActive() && entity.GetRenderComponent().visible)
                renderEntities.push_back(&entity);
        });
        std::sort(renderEntities.begin(), renderEntities.end(),
            [](const Entity* left, const Entity* right)
            {
                const int leftOrder = left->GetRenderComponent().sortingOrder;
                const int rightOrder = right->GetRenderComponent().sortingOrder;
                return leftOrder != rightOrder ? leftOrder < rightOrder : left->GetId() < right->GetId();
            });
        for (const Entity* entityPointer : renderEntities)
        {
            const Entity& entity = *entityPointer;
            const auto& render = entity.GetRenderComponent();

            const auto transform = activeScene.GetRenderWorldTransform(entity.GetId()).value_or(entity.GetTransform());
            const Vector2 scaledSize{
                render.size.x * transform.scale.x,
                render.size.y * transform.scale.y
            };
            const Vector2 effectivePivot = render.legacyPivot
                ? Vector2{0.5F, 0.5F} : render.pivot;
            const Vector2 pivotOffset{
                scaledSize.x * effectivePivot.x,
                scaledSize.y * effectivePivot.y
            };
            const Vector2 center = GetEditorRenderPivotWorld(transform, render);
            const float cosine = std::cos(transform.rotation);
            const float sine = std::sin(transform.rotation);
            const Vector2 localCorners[4]{
                {-pivotOffset.x, -pivotOffset.y},
                {scaledSize.x - pivotOffset.x, -pivotOffset.y},
                {scaledSize.x - pivotOffset.x, scaledSize.y - pivotOffset.y},
                {-pivotOffset.x, scaledSize.y - pivotOffset.y}
            };
            ImVec2 corners[4]{};
            for (int i = 0; i < 4; ++i)
            {
                const Vector2& corner = localCorners[i];
                const Vector2 worldCorner{
                    center.x + corner.x * cosine - corner.y * sine,
                    center.y + corner.x * sine + corner.y * cosine
                };
                corners[i] = toCanvas(worldCorner);
            }

            const ImU32 tint = IM_COL32(render.red, render.green, render.blue, render.alpha);
            SDL_Texture* previewTexture = nullptr;
            if (!render.textureAssetId.empty())
            {
                const AssetMetadata* metadata = m_assetRegistry.Find(render.textureAssetId);
                if (metadata != nullptr && metadata->type == AssetType::Texture)
                {
                    previewTexture = state.getPreviewTexture(*metadata);
                }
            }

            if (previewTexture != nullptr)
            {
                const ImTextureID textureId = (ImTextureID)(intptr_t)previewTexture;
                ImVec2 uvTopLeft(0.0F, 0.0F);
                ImVec2 uvTopRight(1.0F, 0.0F);
                ImVec2 uvBottomRight(1.0F, 1.0F);
                ImVec2 uvBottomLeft(0.0F, 1.0F);
                if (const auto* animation = entity.GetComponent<SpriteAnimation2D>();
                    animation != nullptr && animation->IsConfigurationValid())
                {
                    float textureWidth = 0.0F;
                    float textureHeight = 0.0F;
                    if (SDL_GetTextureSize(previewTexture, &textureWidth, &textureHeight))
                    {
                        const int frameColumn = animation->GetCurrentFrame() % animation->columns;
                        const int frameRow = animation->GetCurrentFrame() / animation->columns;
                        const float sourceX = static_cast<float>(frameColumn) *
                            static_cast<float>(animation->frameWidth);
                        const float sourceY = static_cast<float>(frameRow) *
                            static_cast<float>(animation->frameHeight);
                        if (sourceX + animation->frameWidth <= textureWidth &&
                            sourceY + animation->frameHeight <= textureHeight)
                        {
                            const float u0 = sourceX / textureWidth;
                            const float v0 = sourceY / textureHeight;
                            const float u1 = (sourceX + animation->frameWidth) / textureWidth;
                            const float v1 = (sourceY + animation->frameHeight) / textureHeight;
                            uvTopLeft = ImVec2(u0, v0);
                            uvTopRight = ImVec2(u1, v0);
                            uvBottomRight = ImVec2(u1, v1);
                            uvBottomLeft = ImVec2(u0, v1);
                        }
                    }
                }
                if (render.flipX)
                {
                    std::swap(uvTopLeft, uvTopRight);
                    std::swap(uvBottomLeft, uvBottomRight);
                }
                if (render.flipY)
                {
                    std::swap(uvTopLeft, uvBottomLeft);
                    std::swap(uvTopRight, uvBottomRight);
                }
                drawList->AddImageQuad(
                    textureId,
                    corners[0], corners[1], corners[2], corners[3],
                    uvTopLeft, uvTopRight, uvBottomRight, uvBottomLeft,
                    tint);
            }
            else
            {
                drawList->AddConvexPolyFilled(corners, 4, tint);
                if (!render.textureAssetId.empty())
                {
                    const ImVec2 centerPoint = toCanvas(center);
                    drawList->AddText(centerPoint, ToImU32(palette.missingTexture), "Missing Texture");
                }
            }
            drawList->AddPolyline(corners, 4, ToImU32(palette.entityOutline), ImDrawFlags_Closed, 1.0F);

            if (entity.GetId() == m_selectedEntity)
            {
                drawList->AddPolyline(corners, 4, ToImU32(palette.entitySelected), ImDrawFlags_Closed, 2.0F);
                const ImVec2 labelPosition{corners[0].x, corners[0].y - 18.0F};
                drawList->AddText(labelPosition, ToImU32(palette.entitySelectedLabel), entity.GetName().c_str());
            }
        }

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
        if (m_isPlaying && activeCanvas != nullptr)
        {
            const ImVec2 pointer = ImGui::GetIO().MousePos;
            m_uiInputRouter.Update(
                activeScene,
                activeCanvas,
                {viewportSize.x, viewportSize.y},
                {pointer.x - canvasMin.x, pointer.y - canvasMin.y},
                ImGui::IsMouseDown(ImGuiMouseButton_Left),
                ImGui::IsMouseClicked(ImGuiMouseButton_Left),
                ImGui::IsMouseReleased(ImGuiMouseButton_Left),
                hovered);
            for (const UIButtonClickedEvent2D& event : m_uiInputRouter.GetEvents())
            {
                (void)activeScene.DispatchUIButtonClicked(event.entity);
                std::snprintf(m_statusMessage, sizeof(m_statusMessage),
                    "UI Button clicked: Entity %llu",
                    static_cast<unsigned long long>(event.entity));
            }
        }
        else
        {
            m_uiInputRouter.Reset();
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
                            m_uiInputRouter.GetState(entity.GetId());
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

        // Draw every configured physics shape without exposing backend handles
        // or Box2D types to Editor code. ColliderSet2D is canonical; legacy
        // single-collider components remain visible for unmigrated authoring data.
        if (m_showPhysicsDebugOverlay)
        {
            activeScene.ForEachEntity([&](const Entity& entity)
            {
                const auto* body = entity.GetComponent<PhysicsBody2D>();
                if (body == nullptr || !body->enabled) return;

                const Transform2D transform = activeScene.GetRenderWorldTransform(entity.GetId()).value_or(entity.GetTransform());
                const auto& render = entity.GetRenderComponent();
                Vector2 bodyOrigin = transform.position;
                if (!render.legacyPivot && (render.visible || !render.textureAssetId.empty()))
                {
                    const Vector2 pivotOffset{
                        render.size.x * transform.scale.x * render.pivot.x,
                        render.size.y * transform.scale.y * render.pivot.y
                    };
                    const float pivotCosine = std::cos(transform.rotation);
                    const float pivotSine = std::sin(transform.rotation);
                    bodyOrigin = bodyOrigin + Vector2{
                        pivotOffset.x * pivotCosine - pivotOffset.y * pivotSine,
                        pivotOffset.x * pivotSine + pivotOffset.y * pivotCosine
                    };
                }
                const float bodyCosine = std::cos(transform.rotation);
                const float bodySine = std::sin(transform.rotation);
                const auto localToWorld = [&](const Vector2& local)
                {
                    return Vector2{
                        bodyOrigin.x + local.x * bodyCosine - local.y * bodySine,
                        bodyOrigin.y + local.x * bodySine + local.y * bodyCosine
                    };
                };
                const auto drawCollider = [&](ColliderShape2D shape, const Vector2& offset,
                    const Vector2& halfExtents, float radius, float localRotation, bool isSensor)
                {
                    const ImU32 color = isSensor
                        ? ToImU32(palette.physicsSensor)
                        : ToImU32(palette.physicsSolid);
                    if (shape == ColliderShape2D::Box)
                    {
                        const float angle = transform.rotation + localRotation;
                        const float cosine = std::cos(angle);
                        const float sine = std::sin(angle);
                        const Vector2 center = localToWorld(offset);
                        const Vector2 cornersLocal[4]{
                            {-halfExtents.x, -halfExtents.y},
                            { halfExtents.x, -halfExtents.y},
                            { halfExtents.x,  halfExtents.y},
                            {-halfExtents.x,  halfExtents.y}
                        };
                        ImVec2 corners[4]{};
                        for (int corner = 0; corner < 4; ++corner)
                        {
                            const Vector2& point = cornersLocal[corner];
                            corners[corner] = toCanvas({
                                center.x + point.x * cosine - point.y * sine,
                                center.y + point.x * sine + point.y * cosine
                            });
                        }
                        drawList->AddPolyline(corners, 4, color, ImDrawFlags_Closed, 2.0F);
                    }
                    else
                    {
                        const ImVec2 center = toCanvas(localToWorld(offset));
                        drawList->AddCircle(center, radius * zoom, color, 48, 2.0F);
                    }
                };

                if (const auto* colliderSet = entity.GetComponent<ColliderSet2D>())
                {
                    for (const Collider2D& collider : colliderSet->colliders)
                    {
                        drawCollider(collider.shape, collider.offset, collider.halfExtents,
                            collider.radius, collider.rotation, collider.isSensor);
                    }
                    return;
                }

                if (const auto* box = entity.GetComponent<BoxCollider2D>())
                {
                    drawCollider(ColliderShape2D::Box, box->offset, box->halfExtents,
                        0.0F, box->rotation, box->isSensor);
                }
                if (const auto* circle = entity.GetComponent<CircleCollider2D>())
                {
                    drawCollider(ColliderShape2D::Circle, circle->offset, {},
                        circle->radius, 0.0F, circle->isSensor);
                }
            });
        }

        if (!m_isPlaying)
        {
            if (const Entity* selected = activeScene.FindEntity(m_selectedEntity))
            {
                const auto transform = activeScene.GetWorldTransform(selected->GetId()).value_or(selected->GetTransform());
                const auto& render = selected->GetRenderComponent();
                const Vector2 origin = GetEditorRenderPivotWorld(transform, render);
                const ImVec2 pivot = toCanvas(origin);
                if (m_gizmoMode == EditorGizmoMode::Rotate)
                {
                    drawList->AddCircle(pivot, 58.0F, ToImU32(palette.gizmoRotate), 64, 3.0F);
                    drawList->AddCircleFilled(ImVec2(pivot.x, pivot.y - 58.0F),
                        6.0F, ToImU32(palette.gizmoRotateHandle));
                    drawList->AddText(ImVec2(pivot.x + 8.0F, pivot.y - 76.0F),
                        ToImU32(palette.gizmoRotateLabel), "ROT");
                }
                else
                {
                    const float axisLength = 80.0F / zoom;
                    const float axisCosine = m_gizmoLocalSpace ? std::cos(transform.rotation) : 1.0F;
                    const float axisSine = m_gizmoLocalSpace ? std::sin(transform.rotation) : 0.0F;
                    const Vector2 xAxis{axisCosine, axisSine};
                    const Vector2 yAxis{-axisSine, axisCosine};
                    const ImVec2 xEnd = toCanvas(origin + xAxis * axisLength);
                    const ImVec2 yEnd = toCanvas(origin + yAxis * axisLength);
                    const ImU32 xColor = m_gizmoMode == EditorGizmoMode::Scale
                        ? ToImU32(palette.gizmoScaleX) : ToImU32(palette.gizmoMoveX);
                    const ImU32 yColor = m_gizmoMode == EditorGizmoMode::Scale
                        ? ToImU32(palette.gizmoScaleY) : ToImU32(palette.gizmoMoveY);
                    drawList->AddLine(pivot, xEnd, xColor, 3.0F);
                    drawList->AddLine(pivot, yEnd, yColor, 3.0F);
                    drawList->AddCircleFilled(xEnd, 6.0F, xColor);
                    drawList->AddCircleFilled(yEnd, 6.0F, yColor);
                    drawList->AddText(ImVec2(xEnd.x + 7.0F, xEnd.y - 7.0F),
                        xColor, "X");
                    drawList->AddText(ImVec2(yEnd.x + 7.0F, yEnd.y - 7.0F),
                        yColor, "Y");
                    drawList->AddCircle(pivot, 4.0F, ToImU32(palette.gizmoPivot), 0, 2.0F);
                }
            }
        }

        drawList->PopClipRect();
        const char* toolName = m_gizmoMode == EditorGizmoMode::Rotate ? "Rotate" : (m_gizmoMode == EditorGizmoMode::Scale ? "Scale" : "Move");
        ImGui::TextDisabled("%zu entities | Active tool: %s | Drag the handles to edit the selected transform.",
            activeScene.GetEntityCount(), toolName);
    }
    ImGui::End();
}


} // namespace ember
