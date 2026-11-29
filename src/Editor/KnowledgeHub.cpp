#include "Editor/KnowledgeHub.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <set>
#include <system_error>

namespace ember
{
namespace
{
std::string Lower(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return value;
}
}

bool KnowledgeHub::Load(const std::filesystem::path& docsRoot, std::string installedEngineVersion)
{
    m_pages.clear();
    m_engineVersion.clear();
    m_installedEngineVersion = std::move(installedEngineVersion);
    m_versionWarning.clear();
    m_error.clear();
    m_root = docsRoot;

    if (!m_installedEngineVersion.empty())
    {
        const bool safeVersion = std::all_of(m_installedEngineVersion.begin(),
            m_installedEngineVersion.end(), [](unsigned char ch)
            { return std::isdigit(ch) || ch == '.'; });
        if (!safeVersion || m_installedEngineVersion.front() == '.' ||
            m_installedEngineVersion.back() == '.' ||
            m_installedEngineVersion.find("..") != std::string::npos)
        {
            m_error = "Installed Engine version is not a valid version identifier.";
            return false;
        }

        const auto versionedRoot = docsRoot / "versions" / m_installedEngineVersion;
        std::error_code versionPathError;
        if (std::filesystem::is_regular_file(
            versionedRoot / "knowledge-hub" / "catalog.json", versionPathError))
            m_root = versionedRoot;
    }

    std::ifstream input(m_root / "knowledge-hub" / "catalog.json", std::ios::binary);
    if (!input)
    {
        m_error = "Documentation catalog was not found at " +
            (m_root / "knowledge-hub" / "catalog.json").string();
        return false;
    }

    try
    {
        const auto catalog = nlohmann::json::parse(input);
        if (!catalog.is_object() || catalog.value("schema_version", 0) != 1 ||
            !catalog.contains("engine_version") || !catalog["engine_version"].is_string() ||
            !catalog.contains("pages") || !catalog["pages"].is_array())
        {
            m_error = "Documentation catalog has an unsupported schema.";
            return false;
        }
        m_engineVersion = catalog["engine_version"].get<std::string>();
        if (!m_installedEngineVersion.empty() && m_engineVersion != m_installedEngineVersion)
            m_versionWarning = "Documentation is for EMBER " + m_engineVersion +
                ", but this Editor runs EMBER " + m_installedEngineVersion +
                ". A matching versioned catalog was not found; some instructions may differ.";
        std::set<std::string> ids;
        for (const auto& item : catalog["pages"])
        {
            if (!item.is_object() || !item.contains("id") || !item["id"].is_string() ||
                !item.contains("title") || !item["title"].is_string() ||
                !item.contains("path") || !item["path"].is_string() ||
                !item.contains("category") || !item["category"].is_string() ||
                !item.contains("section") || !item["section"].is_string() ||
                !item.contains("summary") || !item["summary"].is_string() ||
                !item.contains("engine_version") || !item["engine_version"].is_string() ||
                !item.contains("locale") || !item["locale"].is_string() ||
                !item.contains("tags") || !item["tags"].is_array())
            {
                m_error = "Documentation catalog contains an incomplete page entry.";
                m_pages.clear();
                return false;
            }

            DocumentationPage page;
            page.id = item["id"].get<std::string>();
            page.title = item["title"].get<std::string>();
            page.path = item["path"].get<std::string>();
            page.category = item["category"].get<std::string>();
            page.section = item["section"].get<std::string>();
            page.summary = item["summary"].get<std::string>();
            page.engineVersion = item["engine_version"].get<std::string>();
            page.locale = item["locale"].get<std::string>();
            for (const auto& tag : item["tags"])
            {
                if (!tag.is_string())
                {
                    m_error = "Documentation page tags must be strings.";
                    m_pages.clear();
                    return false;
                }
                page.tags.push_back(tag.get<std::string>());
            }

            if (item.contains("sources"))
            {
                if (!item["sources"].is_array())
                {
                    m_error = "Documentation source links must be an array.";
                    m_pages.clear();
                    return false;
                }
                for (const auto& source : item["sources"])
                {
                    if (!source.is_object() || !source.contains("path") ||
                        !source["path"].is_string() || !source.contains("symbol") ||
                        !source["symbol"].is_string() || !source.contains("kind") ||
                        !source["kind"].is_string() || !source.contains("line") ||
                        !source["line"].is_number_integer())
                    {
                        m_error = "Documentation source link metadata is incomplete.";
                        m_pages.clear();
                        return false;
                    }
                    DocumentationSourceLink link;
                    link.path = source["path"].get<std::string>();
                    link.symbol = source["symbol"].get<std::string>();
                    link.kind = source["kind"].get<std::string>();
                    const auto line = source["line"].get<long long>();
                    const bool safePath = link.path.rfind("src/", 0) == 0 &&
                        link.path.find("..") == std::string::npos &&
                        link.path.find('\\') == std::string::npos &&
                        std::all_of(link.path.begin(), link.path.end(), [](unsigned char ch)
                        {
                            return std::isalnum(ch) || ch == '/' || ch == '_' || ch == '-' || ch == '.';
                        });
                    if (!safePath || link.symbol.empty() || line < 1 ||
                        (link.kind != "declaration" && link.kind != "implementation" && link.kind != "test"))
                    {
                        m_error = "Documentation source link contains an unsafe path or invalid symbol.";
                        m_pages.clear();
                        return false;
                    }
                    link.line = static_cast<std::size_t>(line);
                    page.sources.push_back(std::move(link));
                }
            }

            const std::filesystem::path relative(page.path);
            static const std::set<std::string> allowedSections{
                "getting-started", "tutorials", "feature-guides", "api-reference",
                "troubleshooting", "release-notes", "example-projects", "verification"};
            if (page.id.empty() || page.title.empty() || !allowedSections.contains(page.section) || relative.empty() ||
                relative.is_absolute() || relative.extension() != ".md" ||
                page.engineVersion != m_engineVersion || page.locale != "en" ||
                !ids.insert(page.id).second)
            {
                m_error = "Documentation catalog contains invalid or duplicate page metadata.";
                m_pages.clear();
                return false;
            }
            const auto resolved = (m_root / relative).lexically_normal();
            const auto root = m_root.lexically_normal();
            auto rootIt = root.begin();
            auto resolvedIt = resolved.begin();
            for (; rootIt != root.end() && resolvedIt != resolved.end(); ++rootIt, ++resolvedIt)
            {
                if (*rootIt != *resolvedIt) break;
            }
            if (rootIt != root.end() || !std::filesystem::is_regular_file(resolved))
            {
                m_error = "Documentation page is missing or escapes the documentation directory: " + page.path;
                m_pages.clear();
                return false;
            }
            m_pages.push_back(std::move(page));
        }
    }
    catch (const std::exception& exception)
    {
        m_error = std::string("Could not parse documentation catalog: ") + exception.what();
        m_pages.clear();
        return false;
    }

    if (m_pages.empty())
    {
        m_error = "Documentation catalog contains no pages.";
        return false;
    }
    return true;
}

bool KnowledgeHub::LoadFromCandidates(
    const std::vector<std::filesystem::path>& docsRoots,
    std::string installedEngineVersion)
{
    std::string failures;
    for (const auto& root : docsRoots)
    {
        if (root.empty()) continue;
        if (Load(root, installedEngineVersion)) return true;
        if (!failures.empty()) failures += " | ";
        failures += root.string() + ": " + m_error;
    }

    m_pages.clear();
    m_engineVersion.clear();
    m_versionWarning.clear();
    m_root.clear();
    m_error = failures.empty()
        ? "No documentation locations were configured."
        : "Could not load documentation from any configured location. " + failures;
    return false;
}
std::optional<std::size_t> KnowledgeHub::FindPageById(std::string_view id) const
{
    for (std::size_t index = 0; index < m_pages.size(); ++index)
        if (m_pages[index].id == id) return index;
    return std::nullopt;
}

std::vector<std::size_t> KnowledgeHub::Search(std::string query) const
{
    std::vector<std::size_t> matches;
    const std::string needle = Lower(std::move(query));
    for (std::size_t index = 0; index < m_pages.size(); ++index)
    {
        const auto& page = m_pages[index];
        std::string haystack = Lower(page.title + " " + page.category + " " +
            page.summary + " " + page.id);
        for (const auto& tag : page.tags) haystack += " " + Lower(tag);
        if (needle.empty() || haystack.find(needle) != std::string::npos)
            matches.push_back(index);
    }
    return matches;
}

bool KnowledgeHub::ReadPage(std::size_t index, std::string& content, std::string& error) const
{
    content.clear();
    error.clear();
    if (index >= m_pages.size())
    {
        error = "Documentation page index is out of range.";
        return false;
    }
    std::ifstream input(m_root / std::filesystem::u8path(m_pages[index].path),
        std::ios::binary);
    if (!input)
    {
        error = "Could not open documentation page: " + m_pages[index].path;
        return false;
    }
    content.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    if (input.bad())
    {
        error = "An error occurred while reading documentation page: " + m_pages[index].path;
        content.clear();
        return false;
    }
    return true;
}
} // namespace ember
