#include "Editor/SceneUndoHistory.hpp"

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
    ember::SceneUndoHistory history(3, 32);
    history.Reset("A");
    Check(!history.CanUndo() && !history.CanRedo(), "Reset establishes a single baseline snapshot");

    Check(history.Record("B"), "A changed snapshot is recorded");
    Check(history.Record("C"), "A second snapshot is recorded");
    Check(history.CanUndo(), "Undo is available after recording changes");
    Check(*history.Undo() == "B", "Undo returns the previous snapshot");
    Check(history.CanRedo(), "Redo is available after undo");
    Check(*history.Redo() == "C", "Redo returns the next snapshot");

    Check(!history.Record("C"), "Identical snapshots are ignored");
    Check(history.Record("D"), "New edits can be recorded");
    Check(history.GetEntryCount() == 3, "History evicts the oldest entry at its count limit");
    Check(*history.Undo() == "C", "Undo remains valid after count-based eviction");

    Check(history.Record("E"), "Recording after undo creates a new branch");
    Check(!history.CanRedo(), "A new edit discards the redo branch");

    const auto bytesBeforeOversize = history.GetBytesUsed();
    Check(!history.Record(std::string(33, 'x')), "Snapshots larger than the memory budget are rejected");
    Check(history.GetBytesUsed() == bytesBeforeOversize, "Rejected snapshots do not change history");

    ember::SceneUndoHistory byteLimited(10, 4);
    byteLimited.Reset("a");
    Check(byteLimited.Record("bb"), "Small snapshot fits the byte budget");
    Check(byteLimited.Record("cc"), "Second small snapshot fits the byte budget");
    Check(byteLimited.GetBytesUsed() <= 4, "History stays within its byte budget");

    ember::SceneUndoHistory cleanTracking(5, 64);
    cleanTracking.Reset("saved-A");
    Check(cleanTracking.MarkClean("saved-A"), "The current snapshot can be marked clean after saving");
    Check(cleanTracking.IsClean(), "A saved history position is clean");
    Check(cleanTracking.Record("edited-B"), "An edit after saving is recorded");
    Check(!cleanTracking.IsClean(), "Editing moves history away from the saved position");
    Check(*cleanTracking.Undo() == "saved-A", "Undo returns to the saved position");
    Check(cleanTracking.IsClean(), "Undoing back to the saved position clears the dirty state");
    Check(*cleanTracking.Redo() == "edited-B", "Redo reapplies the edit");
    Check(!cleanTracking.IsClean(), "Redoing away from the saved position restores the dirty state");
    Check(cleanTracking.MarkClean("edited-B"), "Saving the current edited snapshot moves the clean marker");
    Check(cleanTracking.IsClean(), "The newly saved position is clean");
    Check(*cleanTracking.Undo() == "saved-A", "Undo can move before the latest saved position");
    Check(!cleanTracking.IsClean(), "Undo before the latest save is dirty");

    ember::SceneUndoHistory branchedClean(5, 64);
    branchedClean.Reset("A");
    Check(branchedClean.Record("B"), "A branch test edit is recorded");
    Check(branchedClean.MarkClean("B"), "The branch test position is marked clean");
    Check(*branchedClean.Undo() == "A", "Undo moves before the clean branch position");
    Check(branchedClean.Record("C"), "A new edit replaces the redo branch");
    Check(!branchedClean.IsClean(), "Discarding a saved redo branch invalidates its clean marker");

    ember::SceneUndoHistory evictedClean(2, 64);
    evictedClean.Reset("A");
    Check(evictedClean.MarkClean("A"), "An eviction test baseline is marked clean");
    Check(evictedClean.Record("B"), "An eviction test edit is recorded");
    Check(evictedClean.Record("C"), "A further edit evicts the clean baseline");
    Check(!evictedClean.IsClean(), "Evicting the saved history position invalidates the clean marker");

    ember::SceneUndoHistory unrecordedClean(5, 4);
    unrecordedClean.Reset("A");
    Check(unrecordedClean.MarkClean("A"), "An oversized-edit test baseline is marked clean");
    Check(!unrecordedClean.Record("oversized"), "An edit exceeding the history budget is not recorded");
    Check(!unrecordedClean.IsClean(), "An unrecorded edit cannot leave the previous state marked clean");

    ember::SceneUndoHistory disabled(0, 0);
    disabled.Reset("x");
    Check(disabled.GetEntryCount() == 0, "Zero-capacity history safely disables recording");

    if (failures != 0)
    {
        std::cerr << failures << " undo history test(s) failed.\n";
        return 1;
    }
    std::cout << "All scene undo history tests passed.\n";
    return 0;
}
