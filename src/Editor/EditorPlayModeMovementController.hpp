#pragma once

#include "Engine/Platform/InputMap.hpp"
#include "Engine/Scene/Scene.hpp"

namespace ember
{
// Applies the Editor's selected-Entity movement controls to the running Scene.
// InputMap frame capture and Scene runtime updates remain owned by EditorApplication.
class EditorPlayModeMovementController
{
public:
    static void ApplySelectedEntityMovement(
        Scene& scene, EntityId selectedEntity, const InputMap& inputMap,
        float deltaSeconds);
};
} // namespace ember
