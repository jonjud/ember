#include "Editor/KnowledgeHub.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\n';
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember_knowledge_hub_tests";
    std::error_code ignored;
    std::filesystem::remove_all(root, ignored);
    std::filesystem::create_directories(root / "knowledge-hub");
    std::filesystem::create_directories(root / "guides");
    {
        std::ofstream catalog(root / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"0.1.0","pages":[{"id":"getting-started","title":"Getting Started","path":"guides/start.md","category":"guide","section":"getting-started","summary":"Create your first project","locale":"en","engine_version":"0.1.0","tags":["beginner","project"]}]})";
        std::ofstream page(root / "guides" / "start.md");
        page << "# Getting Started\nCreate your first project.\n";
    }

    ember::KnowledgeHub hub;
    Check(hub.Load(root, "0.1.0"), "loads a valid documentation catalog for the installed Engine version");
    Check(hub.GetPages().size() == 1, "exposes catalog page metadata");
    Check(hub.MatchesInstalledVersion() && hub.GetInstalledEngineVersion() == "0.1.0",
        "reports a matching installed and documentation version");
    Check(hub.GetPages()[0].section == "getting-started", "loads the navigation section");
    Check(hub.GetPages()[0].sources.empty(), "keeps source links optional for legacy catalog entries");
    Check(hub.FindPageById("getting-started") == std::optional<std::size_t>{0},
        "resolves a stable documentation topic ID");
    Check(!hub.FindPageById("unknown-topic").has_value(),
        "returns no page for an unknown documentation topic ID");
    Check(hub.Search("BEGINNER").size() == 1, "search is case-insensitive and includes tags");
    Check(hub.Search("missing").empty(), "search returns no unrelated pages");
    std::string content, error;
    Check(hub.ReadPage(0, content, error) && content.find("first project") != std::string::npos,
        "reads Markdown content from the documentation root");
    Check(!hub.ReadPage(4, content, error), "rejects out-of-range page indices");

    const auto versionedRoot = root / "versions" / "0.1.0";
    std::filesystem::create_directories(versionedRoot / "knowledge-hub");
    std::filesystem::create_directories(versionedRoot / "guides");
    {
        std::ofstream catalog(versionedRoot / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"0.1.0","pages":[{"id":"versioned-guide","title":"Versioned Guide","path":"guides/versioned.md","category":"guide","section":"getting-started","summary":"Version-specific instructions","locale":"en","engine_version":"0.1.0","tags":["version"]}]})";
        std::ofstream page(versionedRoot / "guides" / "versioned.md");
        page << "# Versioned Guide\\n";
    }
    Check(hub.Load(root, "0.1.0") && hub.GetPages()[0].id == "versioned-guide",
        "prefers the catalog matching the installed Engine version");
    Check(hub.GetRoot() == versionedRoot, "resolves versioned documentation paths from the selected catalog root");
    Check(hub.Load(root, "0.2.0") && !hub.MatchesInstalledVersion(),
        "keeps fallback documentation available when no matching version exists");
    Check(hub.GetVersionWarning().find("0.1.0") != std::string::npos &&
        hub.GetVersionWarning().find("0.2.0") != std::string::npos,
        "explains installed-versus-documentation version differences");
    // Source-link tests below target the fallback catalog. Remove the matching
    // versioned fixture so Load(root, "0.1.0") cannot keep selecting it.
    std::filesystem::remove_all(versionedRoot, ignored);
    Check(!hub.Load(root, "../0.1.0"), "rejects unsafe installed-version path identifiers");
    {
        std::ofstream catalog(root / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"0.1.0","pages":[{"id":"api","title":"API","path":"guides/start.md","category":"reference","section":"api-reference","summary":"API source links","locale":"en","engine_version":"0.1.0","tags":[],"sources":[{"path":"src/Engine/Scene/Scene.hpp","symbol":"ember::Scene","kind":"declaration","line":43},{"path":"../outside.cpp","symbol":"Unsafe","kind":"implementation","line":1}]}]})";
    }
    Check(!hub.Load(root, "0.1.0"), "rejects source links that escape the source tree");
    {
        std::ofstream catalog(root / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"0.1.0","pages":[{"id":"api","title":"API","path":"guides/start.md","category":"reference","section":"api-reference","summary":"API source links","locale":"en","engine_version":"0.1.0","tags":[],"sources":[{"path":"src/Engine/Scene/Scene.hpp","symbol":"ember::Scene","kind":"declaration","line":43}]}]})";
    }
    Check(hub.Load(root, "0.1.0") && hub.GetPages()[0].sources.size() == 1 &&
        hub.GetPages()[0].sources[0].symbol == "ember::Scene" &&
        hub.GetPages()[0].sources[0].line == 43,
        "loads validated declaration links with exact source line metadata");
    const auto updatedRoot = root / "updated-documentation";
    std::filesystem::create_directories(updatedRoot / "knowledge-hub");
    std::filesystem::create_directories(updatedRoot / "guides");
    {
        std::ofstream catalog(updatedRoot / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"0.1.0","pages":[{"id":"updated-guide","title":"Updated Guide","path":"guides/updated.md","category":"guide","section":"getting-started","summary":"Updated offline instructions","locale":"en","engine_version":"0.1.0","tags":["updated"]}]})";
        std::ofstream page(updatedRoot / "guides" / "updated.md");
        page << "# Updated Guide\\n";
    }
    Check(hub.LoadFromCandidates({updatedRoot, root}, "0.1.0") &&
        hub.GetRoot() == updatedRoot && hub.GetPages()[0].id == "updated-guide",
        "prefers a valid external documentation bundle over the bundled copy");
    Check(hub.LoadFromCandidates({root / "missing-override", root}, "0.1.0") &&
        hub.GetRoot() == root,
        "falls back to bundled documentation when the external override is unavailable");

    {
        std::ofstream catalog(root / "knowledge-hub" / "catalog.json");
        catalog << R"({"schema_version":1,"engine_version":"9.9.9","pages":[{"id":"bad","title":"Bad","path":"../outside.md","category":"guide","section":"not-a-section","summary":"bad","locale":"en","engine_version":"9.9.9","tags":["bad"]}]})";
    }
    Check(!hub.Load(root), "rejects a page whose path escapes the documentation root");
    Check(!hub.GetError().empty(), "reports catalog and page validation errors");

    std::filesystem::remove_all(root, ignored);
    return failures == 0 ? 0 : 1;
}
