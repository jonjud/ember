#pragma once

#include "Editor/EditorContext.hpp"

#include <functional>
#include <string>

namespace ember
{
class EditorStudioBrandingPanel
{
public:
    void Draw(EditorContext& context, bool& openRequested,
        char (&brandName)[65], int& defaultTheme, float (&accent)[4],
        std::string& validationMessage, const std::function<void()>& saveJson);
};
} // namespace ember
