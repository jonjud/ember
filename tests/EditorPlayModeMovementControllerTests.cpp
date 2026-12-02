#include "Editor/EditorPlayModeMovementController.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

namespace
{
int g_failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "FAILED: " << message << '\n';
        ++g_failures;
    }
}

bool Near(float actual, float expected)
{
    return std::fabs(actual - expected) < 0.001F;
}
}

int main()
{
    using namespace ember;

    Scene scene("Play Mode Movement");
    Entity& player = scene.CreateEntity("Player");
    player.GetMovementComponent().enabled = true;
    player.GetMovementComponent().speed = 100.0F;
    const EntityId playerId = player.GetId();

    InputMap input = InputMap::CreateDefaultMovementMap();
    input.Update({SDL_SCANCODE_D});
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 0.01F);
    Check(Near(player.GetTransform().position.x, 1.0F) &&
        Near(player.GetTransform().position.y, 0.0F),
        "Right input moves the selected Entity by speed times delta");

    input.Update({SDL_SCANCODE_W, SDL_SCANCODE_D});
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 0.01F);
    Check(Near(player.GetTransform().position.x, 1.7071067F) &&
        Near(player.GetTransform().position.y, -0.7071067F),
        "Diagonal movement is normalized");

    input.Update({SDL_SCANCODE_D});
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 1.0F);
    Check(Near(player.GetTransform().position.x, 6.7071067F),
        "Movement delta is capped at 50 milliseconds");

    input.Update({});
    const Vector2 beforeIdle = player.GetTransform().position;
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 0.05F);
    Check(Near(player.GetTransform().position.x, beforeIdle.x) &&
        Near(player.GetTransform().position.y, beforeIdle.y),
        "No pressed movement action leaves the Entity stationary");

    player.GetMovementComponent().enabled = false;
    input.Update({SDL_SCANCODE_D});
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 0.05F);
    Check(Near(player.GetTransform().position.x, beforeIdle.x),
        "Disabled movement component prevents movement");

    player.GetMovementComponent().enabled = true;
    player.SetActive(false);
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, playerId, input, 0.05F);
    Check(Near(player.GetTransform().position.x, beforeIdle.x),
        "Inactive Entity is not moved");

    const Vector2 beforeMissing = player.GetTransform().position;
    EditorPlayModeMovementController::ApplySelectedEntityMovement(
        scene, 999999, input, 0.05F);
    Check(Near(player.GetTransform().position.x, beforeMissing.x),
        "Missing selected Entity is safely ignored");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " Editor Play Mode movement test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Editor Play Mode movement tests passed.\n";
    return EXIT_SUCCESS;
}
