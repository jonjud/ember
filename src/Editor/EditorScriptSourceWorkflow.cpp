#include "Editor/EditorScriptSourceWorkflow.hpp"

#include "Editor/EditorScriptSourceFileService.hpp"
#include "Editor/EditorScriptValidationService.hpp"

#include <cstdio>
#include <utility>

namespace ember
{
namespace
{
EditorScriptSourceWorkflowResult Failure(std::string message)
{
    EditorScriptSourceWorkflowResult result;
    result.statusMessage = std::move(message);
    return result;
}

std::string FormatMessage(const char* format, const char* value)
{
    char buffer[512]{};
    (void)std::snprintf(buffer, sizeof(buffer), format, value);
    return buffer;
}

const AssetMetadata* FindScript(
    const AssetRegistry& assets, const std::string& assetId,
    const std::filesystem::path& sourcePath)
{
    const AssetMetadata* metadata = assets.Find(assetId);
    if (metadata == nullptr || metadata->type != AssetType::Script ||
        metadata->source != sourcePath)
        return nullptr;
    return metadata;
}
}

EditorScriptSourceWorkflowResult EditorScriptSourceWorkflow::Open(
    const AssetRegistry& assets, const std::string& selectedAssetId,
    const std::string& currentAssetId,
    const std::filesystem::path& currentSourcePath, bool isDirty)
{
    const AssetMetadata* selected = assets.Find(selectedAssetId);
    if (selected == nullptr || selected->type != AssetType::Script)
        return Failure("Select a Script asset first");

    if (isDirty && currentAssetId != selected->assetId)
        return Failure("Save the current Script before opening another asset");

    if (currentAssetId == selected->assetId && !currentSourcePath.empty())
    {
        EditorScriptSourceWorkflowResult result;
        result.succeeded = true;
        result.alreadyOpen = true;
        return result;
    }

    const auto resolved = assets.GetDirectory().Resolve(selected->source);
    if (!resolved)
        return Failure("Script source path is invalid or outside the asset directory");

    std::string error;
    const auto source = EditorScriptSourceFileService::Read(*resolved, &error);
    if (!source)
        return Failure(FormatMessage("Could not open Script source: %.190s", error.c_str()));

    EditorScriptSourceWorkflowResult result;
    result.succeeded = true;
    result.source = *source;
    result.statusMessage = FormatMessage(
        "Opened Script source: %.180s", selected->assetId.c_str());
    return result;
}

EditorScriptSourceWorkflowResult EditorScriptSourceWorkflow::Reload(
    const AssetRegistry& assets, const std::string& assetId,
    const std::filesystem::path& sourcePath, bool isDirty)
{
    if (assetId.empty() || sourcePath.empty())
        return Failure("No Script source is open");
    if (isDirty)
        return Failure("Discard unsaved edits before reloading from disk");

    if (FindScript(assets, assetId, sourcePath) == nullptr)
        return Failure("Script asset changed or is no longer indexed; refresh before reloading");

    const auto resolved = assets.GetDirectory().Resolve(sourcePath);
    if (!resolved)
        return Failure("Script source path is invalid or outside the asset directory");

    std::string error;
    const auto source = EditorScriptSourceFileService::Read(*resolved, &error);
    if (!source)
        return Failure(FormatMessage("Could not reload Script source: %.180s", error.c_str()));

    EditorScriptSourceWorkflowResult result;
    result.succeeded = true;
    result.source = *source;
    result.statusMessage = FormatMessage(
        "Reloaded Script source from disk: %.160s", assetId.c_str());
    return result;
}

EditorScriptSourceWorkflowResult EditorScriptSourceWorkflow::Validate(
    const AssetRegistry& assets, const std::string& assetId,
    const std::filesystem::path& sourcePath, std::string_view source)
{
    if (assetId.empty() || sourcePath.empty())
        return Failure("No Script source is open");

    const AssetMetadata* metadata = FindScript(assets, assetId, sourcePath);
    if (metadata == nullptr)
        return Failure("Script asset changed or is no longer indexed; refresh before validating");

    EditorScriptSourceWorkflowResult result;
    result.succeeded = true;
    if (metadata->scriptLanguage != "lua")
    {
        result.statusMessage = FormatMessage(
            "No validator is available for Script language: %.150s",
            metadata->scriptLanguage.c_str());
        return result;
    }

    result.validation = EditorScriptValidationService::Validate(
        source, sourcePath.generic_string());
    if (result.validation.succeeded)
        result.statusMessage = FormatMessage(
            "Script syntax is valid: %.170s", assetId.c_str());
    else
    {
        char buffer[256]{};
        (void)std::snprintf(buffer, sizeof(buffer),
            "Script syntax error at line %zu, column %zu",
            result.validation.line, result.validation.column);
        result.statusMessage = buffer;
    }
    return result;
}

EditorScriptSourceWorkflowResult EditorScriptSourceWorkflow::Save(
    const AssetRegistry& assets, const std::string& assetId,
    const std::filesystem::path& sourcePath, std::string_view originalSource,
    std::string_view editedSource, bool isPlaying)
{
    if (assetId.empty() || sourcePath.empty())
        return Failure("No Script source is open");
    if (isPlaying)
        return Failure("Stop Play Mode before saving Script source");

    if (FindScript(assets, assetId, sourcePath) == nullptr)
        return Failure("Script asset changed or is no longer indexed; refresh before saving");

    const auto resolved = assets.GetDirectory().Resolve(sourcePath);
    if (!resolved)
        return Failure("Script source path is invalid or outside the asset directory");

    std::string error;
    if (!EditorScriptSourceFileService::SaveIfUnchanged(
            *resolved, originalSource, editedSource, &error))
        return Failure(FormatMessage("Could not safely save Script source: %.190s", error.c_str()));

    EditorScriptSourceWorkflowResult result;
    result.succeeded = true;
    result.statusMessage = FormatMessage("Saved Script source: %.180s", assetId.c_str());
    return result;
}
} // namespace ember
