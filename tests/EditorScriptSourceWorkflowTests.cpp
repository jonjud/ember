#include "Editor/EditorScriptSourceWorkflow.hpp"

#include "Engine/Resources/AssetMetadataStore.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace
{
int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
    else
        std::cout << "[PASS] " << message << '\n';
}

void WriteText(const std::filesystem::path& path, const std::string& contents)
{
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output << contents;
}

std::string ReadText(const std::filesystem::path& path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember_editor_script_source_workflow_tests";
    std::error_code filesystemError;
    std::filesystem::remove_all(root, filesystemError);
    std::filesystem::create_directories(root, filesystemError);

    const auto sourcePath = root / "sample.lua";
    WriteText(sourcePath, "local answer = 42\n");
    ember::AssetMetadata metadata;
    metadata.assetId = "script-one";
    metadata.type = ember::AssetType::Script;
    metadata.source = "sample.lua";
    metadata.scriptLanguage = "lua";
    std::string error;
    Check(ember::AssetMetadataStore::Save(
        root / "sample.lua.emberasset", metadata, &error),
        "Test Script metadata is created");

    ember::AssetRegistry assets(root);
    Check(assets.Scan(), "Asset registry scans the test project");

    const auto opened = ember::EditorScriptSourceWorkflow::Open(
        assets, "script-one", "", {}, false);
    Check(opened.succeeded && opened.source == "local answer = 42\n",
        "Open loads the selected Script source");
    Check(!opened.statusMessage.empty(), "Open reports a success status");

    const auto alreadyOpen = ember::EditorScriptSourceWorkflow::Open(
        assets, "script-one", "script-one", "sample.lua", false);
    Check(alreadyOpen.succeeded && alreadyOpen.alreadyOpen,
        "Opening the active Script focuses the existing document");

    const auto blockedOpen = ember::EditorScriptSourceWorkflow::Open(
        assets, "script-one", "another-script", "other.lua", true);
    Check(!blockedOpen.succeeded &&
        blockedOpen.statusMessage.find("Save the current Script") != std::string::npos,
        "Open protects a dirty document from being replaced");

    const auto noSelection = ember::EditorScriptSourceWorkflow::Open(
        assets, "", "", {}, false);
    Check(!noSelection.succeeded, "Open rejects an empty selection");

    WriteText(sourcePath, "local answer = 43\n");
    const auto blockedReload = ember::EditorScriptSourceWorkflow::Reload(
        assets, "script-one", "sample.lua", true);
    Check(!blockedReload.succeeded, "Reload refuses to discard dirty edits");

    const auto reloaded = ember::EditorScriptSourceWorkflow::Reload(
        assets, "script-one", "sample.lua", false);
    Check(reloaded.succeeded && reloaded.source == "local answer = 43\n",
        "Reload reads the current file from disk");

    const auto valid = ember::EditorScriptSourceWorkflow::Validate(
        assets, "script-one", "sample.lua", "local answer = 42\n");
    Check(valid.succeeded && valid.validation.hasResult &&
        valid.validation.succeeded, "Validate accepts valid Lua source");

    const auto invalid = ember::EditorScriptSourceWorkflow::Validate(
        assets, "script-one", "sample.lua", "local = 42\n");
    Check(invalid.succeeded && invalid.validation.hasResult &&
        !invalid.validation.succeeded && invalid.validation.line > 0,
        "Validate returns Lua syntax diagnostics");

    const auto stale = ember::EditorScriptSourceWorkflow::Validate(
        assets, "script-one", "renamed.lua", "return true");
    Check(!stale.succeeded, "Validate rejects stale asset paths");

    const auto playModeSave = ember::EditorScriptSourceWorkflow::Save(
        assets, "script-one", "sample.lua", "local answer = 43\n",
        "local answer = 44\n", true);
    Check(!playModeSave.succeeded, "Save is blocked during Play Mode");

    const auto saved = ember::EditorScriptSourceWorkflow::Save(
        assets, "script-one", "sample.lua", "local answer = 43\n",
        "local answer = 44\n", false);
    Check(saved.succeeded && ReadText(sourcePath) == "local answer = 44\n",
        "Save writes edited source when disk content is unchanged");

    WriteText(sourcePath, "external edit\n");
    const auto externalChange = ember::EditorScriptSourceWorkflow::Save(
        assets, "script-one", "sample.lua", "local answer = 44\n",
        "local answer = 45\n", false);
    Check(!externalChange.succeeded &&
        externalChange.statusMessage.find("Could not safely save") != std::string::npos,
        "Save protects external changes from being overwritten");

    std::filesystem::remove_all(root, filesystemError);
    if (failures != 0) return 1;
    std::cout << "All Editor Script source workflow tests passed.\n";
    return 0;
}
