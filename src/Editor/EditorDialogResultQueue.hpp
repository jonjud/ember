#pragma once

#include <deque>
#include <mutex>
#include <string>
#include <utility>

namespace ember
{
enum class EditorDialogRequestType
{
    OpenProject,
    ImportTheme,
    ExportTheme,
    ExportStudioBranding
};

struct EditorPendingDialogResult
{
    EditorDialogRequestType type = EditorDialogRequestType::OpenProject;
    std::string pathUtf8;
    bool cancelled = true;
};

// Thread-safe handoff from SDL's asynchronous callbacks to the Editor main loop.
// Callbacks only enqueue copied data; all Editor state changes happen after Drain().
class EditorDialogResultQueue
{
public:
    void Enqueue(EditorDialogRequestType type, const char* selectedPath)
    {
        EditorPendingDialogResult result;
        result.type = type;
        result.cancelled = selectedPath == nullptr || selectedPath[0] == '\0';
        if (!result.cancelled) result.pathUtf8 = selectedPath;

        std::lock_guard lock(m_mutex);
        m_results.push_back(std::move(result));
    }

    [[nodiscard]] std::deque<EditorPendingDialogResult> Drain()
    {
        std::deque<EditorPendingDialogResult> pending;
        {
            std::lock_guard lock(m_mutex);
            pending.swap(m_results);
        }
        return pending;
    }

private:
    std::mutex m_mutex;
    std::deque<EditorPendingDialogResult> m_results;
};
} // namespace ember
