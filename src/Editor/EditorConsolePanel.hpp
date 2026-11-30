#pragma once

#include "Editor/EditorContext.hpp"

namespace ember
{
class EditorConsolePanel
{
public:
    void Draw(EditorContext& context);
    [[nodiscard]] bool& OpenFlag() { return m_isOpen; }

private:
    bool m_isOpen = true;
    char m_logTextFilter[128]{};
    int m_logLevelFilter = 0;
};
} // namespace ember
