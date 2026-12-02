#include "Editor/EditorPlayModeMovementController.hpp"

#include <algorithm>
#include <cmath>

namespace ember
{
void EditorPlayModeMovementController::ApplySelectedEntityMovement(
    Scene& scene, EntityId selectedEntity, const InputMap& inputMap,
    float deltaSeconds)
{
    Entity* entity = scene.FindEntity(selectedEntity);
    if (entity == nullptr || !entity->IsActive())
        return;

    const MovementComponent2D& movement = entity->GetMovementComponent();
    if (!movement.enabled || movement.speed <= 0.0F)
        return;

    Vector2 direction{};
    if (inputMap.IsActionDown("MoveLeft")) direction.x -= 1.0F;
    if (inputMap.IsActionDown("MoveRight")) direction.x += 1.0F;
    if (inputMap.IsActionDown("MoveUp")) direction.y -= 1.0F;
    if (inputMap.IsActionDown("MoveDown")) direction.y += 1.0F;

    const float lengthSquared = direction.x * direction.x + direction.y * direction.y;
    if (lengthSquared <= 0.0F)
        return;

    const float inverseLength = 1.0F / std::sqrt(lengthSquared);
    const float clampedDelta = std::clamp(deltaSeconds, 0.0F, 0.05F);
    auto& position = entity->GetTransform().position;
    position.x += direction.x * inverseLength * movement.speed * clampedDelta;
    position.y += direction.y * inverseLength * movement.speed * clampedDelta;
}
} // namespace ember
