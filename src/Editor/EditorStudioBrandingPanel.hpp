#pragma once

#include "Editor/EditorContext.hpp"
#include "Editor/EditorTheme.hpp"

#include <functional>
#include <string>

namespace ember
{
class EditorStudioBrandingPanel
{
public:
    void Draw(EditorContext& context, bool& openRequested,
        std::string& brandName, EditorThemeKind& defaultTheme, float (&accent)[4],
        std::string& validationMessage, const std::function<void()>& saveJson);
};
} // namespace ember
