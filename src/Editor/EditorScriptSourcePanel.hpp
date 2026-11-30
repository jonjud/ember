#pragma once

#include "Editor/EditorContext.hpp"

#include <array>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <string>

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
        bool& hasValidationResult,
        bool& validationSucceeded,
        std::string& validationMessage,
        std::size_t& validationLine,
        std::size_t& validationColumn,
        const std::function<void()>& saveSource,
        const std::function<void()>& validateSource,
        const std::function<void()>& reloadSource);
};
} // namespace ember
