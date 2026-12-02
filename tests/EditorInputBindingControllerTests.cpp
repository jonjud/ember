#include "Editor/EditorInputBindingController.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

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

SDL_KeyboardEvent Key(SDL_Scancode scancode)
{
    SDL_KeyboardEvent key{};
    key.scancode = scancode;
    return key;
}
}

int main()
{
    using namespace ember;
    InputMap map = InputMap::CreateDefaultMovementMap();
    std::string action = "MoveLeft";
    std::string status;
    int saves = 0;
    const auto save = [&]() { ++saves; return true; };

    Check(EditorInputBindingController::ProcessRebindKey(
        Key(SDL_SCANCODE_A), action, map, true, save, status),
        "Rebind key is consumed");
    Check(action.empty(), "Successful rebind exits capture mode");
    Check(map.GetBindings("MoveLeft").size() == 1 &&
        map.GetBindings("MoveLeft").front() == SDL_SCANCODE_A,
        "Replace rebind replaces existing bindings");
    Check(saves == 1 && status.find("Bound MoveLeft") == 0,
        "Successful rebind saves and reports status");

    action = "MoveRight";
    const auto originalRight = map.GetBindings("MoveRight");
    Check(EditorInputBindingController::ProcessRebindKey(
        Key(SDL_SCANCODE_A), action, map, true, save, status),
        "Conflicting rebind is consumed");
    Check(map.GetBindings("MoveRight") == originalRight,
        "Conflicting rebind leaves bindings unchanged");
    Check(status.find("Key already belongs to MoveLeft") == 0,
        "Conflicting rebind reports the owning action");

    action = "MoveUp";
    Check(EditorInputBindingController::ProcessRebindKey(
        Key(SDL_SCANCODE_B), action, map, false,
        [] { return false; }, status),
        "Add-key rebind is consumed");
    Check(map.GetBindings("MoveUp").size() == 3 &&
        map.GetBindings("MoveUp").back() == SDL_SCANCODE_B,
        "Add-key rebind preserves existing bindings");
    Check(status.find("could not be saved") != std::string::npos,
        "Failed persistence is reported after binding changes");

    action = "MoveDown";
    Check(EditorInputBindingController::ProcessRebindKey(
        Key(SDL_SCANCODE_ESCAPE), action, map, true, save, status),
        "Escape is consumed while rebinding");
    Check(action.empty() && status == "Key binding cancelled",
        "Escape cancels rebinding");

    action = "MoveDown";
    Check(EditorInputBindingController::ProcessRebindKey(
        Key(SDL_SCANCODE_UNKNOWN), action, map, true, save, status),
        "Unknown key event is consumed while rebinding");
    Check(action == "MoveDown",
        "Unknown key event keeps capture mode active");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " editor input binding controller test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All editor input binding controller tests passed.\n";
    return EXIT_SUCCESS;
}
