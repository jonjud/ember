#pragma once

#include "Editor/EditorScriptValidationService.hpp"
#include "Engine/Resources/AssetRegistry.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace ember
{
struct EditorScriptSourceWorkflowResult
{
    bool succeeded = false;
    bool alreadyOpen = false;
    std::string source;
    std::string statusMessage;
    EditorScriptValidationState validation;
};

// Coordinates the Editor's Script document lifecycle while leaving UI state
// and the editable buffer owned by EditorApplication.
class EditorScriptSourceWorkflow
{
public:
    [[nodiscard]] static EditorScriptSourceWorkflowResult Open(
        const AssetRegistry& assets, const std::string& selectedAssetId,
        const std::string& currentAssetId,
        const std::filesystem::path& currentSourcePath, bool isDirty);

    [[nodiscard]] static EditorScriptSourceWorkflowResult Reload(
        const AssetRegistry& assets, const std::string& assetId,
        const std::filesystem::path& sourcePath, bool isDirty);

    [[nodiscard]] static EditorScriptSourceWorkflowResult Validate(
        const AssetRegistry& assets, const std::string& assetId,
        const std::filesystem::path& sourcePath, std::string_view source);

    [[nodiscard]] static EditorScriptSourceWorkflowResult Save(
        const AssetRegistry& assets, const std::string& assetId,
        const std::filesystem::path& sourcePath, std::string_view originalSource,
        std::string_view editedSource, bool isPlaying);
};
} // namespace ember
