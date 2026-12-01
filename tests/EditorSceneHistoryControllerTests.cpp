#include "Editor/EditorSceneHistoryController.hpp"
#include "Engine/Scene/ComponentRegistry.hpp"

#include <iostream>
#include <string>

namespace
{
int failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\n';
    }
}
}

int main()
{
    ember::ComponentRegistry registry;
    ember::EditorSceneHistoryController history;
    ember::Scene scene("Saved Scene");
    std::string error;

    Check(history.Reset(scene, registry, true, error),
        "Reset serializes the baseline scene");
    Check(history.IsClean(), "Reset can mark the baseline scene clean");
    Check(!history.CanUndo() && !history.CanRedo(),
        "A reset history has no undo or redo entry");

    scene.SetName("Edited Scene");
    Check(history.Record(scene, registry, error),
        "A changed scene can be recorded");
    Check(history.CanUndo() && !history.IsClean(),
        "Recording an edit enables undo and marks the scene dirty");

    auto undone = history.Undo(registry, error);
    Check(undone.has_value(), "Undo restores a serialized scene snapshot");
    if (undone)
        Check(undone->GetName() == "Saved Scene",
            "Undo restores the previous scene contents");
    Check(history.IsClean(), "Undoing to the saved baseline restores clean state");

    auto redone = history.Redo(registry, error);
    Check(redone.has_value(), "Redo restores the next serialized scene snapshot");
    if (redone)
        Check(redone->GetName() == "Edited Scene",
            "Redo restores the edited scene contents");
    Check(!history.IsClean(), "Redoing away from the saved baseline marks the scene dirty");

    if (redone)
    {
        Check(history.MarkClean(*redone, registry, error),
            "The current scene can be marked clean after saving");
        Check(history.IsClean(), "MarkClean updates the saved history position");
    }

    if (failures != 0)
    {
        std::cerr << failures << " Editor scene history test(s) failed.\n";
        return 1;
    }
    std::cout << "All Editor scene history controller tests passed.\n";
    return 0;
}
