#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <string>
#include <vector>

namespace ember
{
struct DocumentationSourceLink
{
    std::string path;
    std::string symbol;
    std::string kind;
    std::size_t line = 0;
};

struct DocumentationPage
{
    std::string id;
    std::string title;
    std::string path;
    std::string category;
    std::string section;
    std::string summary;
    std::string locale;
    std::string engineVersion;
    std::vector<std::string> tags;
    std::vector<DocumentationSourceLink> sources;
};

class KnowledgeHub
{
public:
    [[nodiscard]] bool Load(const std::filesystem::path& docsRoot, std::string installedEngineVersion = {});
    [[nodiscard]] bool LoadFromCandidates(const std::vector<std::filesystem::path>& docsRoots,
        std::string installedEngineVersion = {});
    [[nodiscard]] const std::vector<DocumentationPage>& GetPages() const noexcept { return m_pages; }
    [[nodiscard]] std::vector<std::size_t> Search(std::string query) const;
    [[nodiscard]] std::optional<std::size_t> FindPageById(std::string_view id) const;
    [[nodiscard]] bool ReadPage(std::size_t index, std::string& content, std::string& error) const;
    [[nodiscard]] const std::string& GetEngineVersion() const noexcept { return m_engineVersion; }
    [[nodiscard]] const std::string& GetInstalledEngineVersion() const noexcept { return m_installedEngineVersion; }
    [[nodiscard]] const std::string& GetVersionWarning() const noexcept { return m_versionWarning; }
    [[nodiscard]] bool MatchesInstalledVersion() const noexcept { return m_versionWarning.empty(); }
    [[nodiscard]] const std::string& GetError() const noexcept { return m_error; }
    [[nodiscard]] const std::filesystem::path& GetRoot() const noexcept { return m_root; }

private:
    std::filesystem::path m_root;
    std::string m_engineVersion;
    std::string m_installedEngineVersion;
    std::string m_versionWarning;
    std::string m_error;
    std::vector<DocumentationPage> m_pages;
};
} // namespace ember
