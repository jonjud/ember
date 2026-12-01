#pragma once

namespace ember
{
enum class EditorGizmoMode
{
    Move,
    Rotate,
    Scale
};

enum class PendingSceneChange
{
    None,
    NewScene,
    LoadScene
};
} // namespace ember
