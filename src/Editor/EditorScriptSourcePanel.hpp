#pragma once

#include "Editor/EditorContext.hpp"
#include "Editor/EditorScriptValidationService.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace ember
{
class EditorScriptSourcePanel
{
public:
    void Draw(EditorContext& context,
        bool& isOpen,
        bool& isDirty,
        bool& allowClose,
        std::string& assetId,
        std::string& originalSource,
        std::filesystem::path& sourcePath,
        std::array<char, 65536>& sourceBuffer,
        EditorScriptValidationState& validation,
        const std::function<void()>& saveSource,
        const std::function<void()>& validateSource,
        const std::function<void()>& reloadSource);

private:
    int m_caretLine = 0;
    int m_caretColumn = 0;
    std::string m_lastDocumentPath;
    std::vector<std::string> m_dismissedIntelligenceSuggestionIds;
};
} // namespace ember
