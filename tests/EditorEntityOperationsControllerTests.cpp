#include "Editor/EditorEntityOperationsController.hpp"

#include <iostream>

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
    ember::Scene scene("Entity Operations");
    ember::EntitySelection selection;
    ember::EditorEntityOperationsController operations;

    const ember::EntityId first = operations.Create(scene, selection);
    Check(first != 0 && scene.FindEntity(first) != nullptr,
        "Create adds an Entity to the Scene");
    Check(selection.Size() == 1 && selection.Primary() == first,
        "Create selects the new Entity");

    const ember::EntityId second = operations.Create(scene, selection);
    Check(second != 0 && scene.FindEntity(second) != nullptr,
        "A second Entity can be created");
    const auto duplicates = operations.Duplicate(scene, selection);
    Check(duplicates.size() == 1 && scene.FindEntity(duplicates.front()) != nullptr,
        "Duplicate copies each selected Entity");
    Check(selection.Size() == 1 && selection.Primary() == duplicates.front(),
        "Duplicate selects the new copies");

    selection.SelectAll(scene.GetEntityIds());
    Check(selection.Size() == scene.GetEntityCount(),
        "SelectAll selects every Scene Entity");

    const std::size_t deleted = operations.Delete(scene, selection);
    Check(deleted == 3 && scene.IsEmpty(),
        "Delete removes all selected Entities");
    Check(selection.Empty() && selection.Primary() == 0,
        "Delete clears selection after successful removal");

    const ember::EntityId survivorA = operations.Create(scene, selection);
    const ember::EntityId survivorB = operations.Create(scene, selection);
    selection.SelectAll(scene.GetEntityIds());
    Check(scene.DestroyEntity(survivorA), "Test removes an Entity outside the controller");
    operations.Prune(scene, selection);
    Check(selection.Size() == 1 && selection.Primary() == survivorB,
        "Prune removes stale IDs and keeps a surviving primary");

    if (failures != 0)
    {
        std::cerr << failures << " Editor entity operations test(s) failed.\n";
        return 1;
    }
    std::cout << "All Editor entity operations controller tests passed.\n";
    return 0;
}
