#pragma once

#include "Editor/EditorContext.hpp"
#include "Editor/EditorModes.hpp"
#include "Engine/Renderer/Camera2D.hpp"
#include "Engine/UI/UIInputRouter2D.hpp"

#include <functional>

struct SDL_Texture;

namespace ember
{
struct EditorViewportState
{
    Camera2D& camera;
    UIInputRouter2D& uiInputRouter;
    EntityId& selectedEntity;
    EntityId& dragEntityId;
    Vector2& dragStartMouseWorld;
    Vector2& dragStartEntityPosition;
    Vector2& dragGizmoAxis;
    bool& draggingGizmoAxis;
    EditorGizmoMode& gizmoMode;
    bool& gizmoLocalSpace;
    int& dragGizmoAxisIndex;
    bool& snapTransforms;
    bool& showPhysicsDebugOverlay;
    bool& sceneDirty;
    float& positionSnap;
    float& rotationSnapDegrees;
    float& scaleSnap;
    bool& draggingRotationGizmo;
    bool& draggingScaleGizmo;
    bool& viewportTransformChanged;
    float& dragStartEntityRotation;
    float& dragStartMouseAngle;
    Vector2& dragStartEntityScale;
    std::function<SDL_Texture*(const AssetMetadata&)> getPreviewTexture;
    std::function<void()> markSceneDirty;
    std::function<void()> commitViewportTransformHistory;
};

class EditorViewportPanel
{
public:
    void Draw(EditorContext& context, EditorViewportState& state);
};
} // namespace ember
