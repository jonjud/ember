#include "Editor/ClangdDiscovery.hpp"

#include <cstdlib>
#include <string>
#include <system_error>
#include <vector>

#ifndef _WIN32
#include <unistd.h>
#endif

namespace ember
{
namespace
{
std::filesystem::path PathFromUtf8(std::string_view value)
{
    std::u8string encoded;
    encoded.reserve(value.size());
    for (const unsigned char byte : value)
        encoded.push_back(static_cast<char8_t>(byte));
    return std::filesystem::path(encoded);
}

std::vector<std::filesystem::path> ExecutableCandidates(
    const std::filesystem::path& value)
{
    if (value.empty()) return {};
    std::error_code error;
    if (std::filesystem::is_directory(value, error))
    {
#ifdef _WIN32
        return {value / "clangd.exe", value / "clangd"};
#else
        return {value / "clangd"};
#endif
    }
    return {value};
}

bool IsUsableExecutable(const std::filesystem::path& candidate)
{
    std::error_code error;
    if (!std::filesystem::is_regular_file(candidate, error) || error) return false;
#ifdef _WIN32
    return true;
#else
    return access(candidate.c_str(), X_OK) == 0;
#endif
}

std::optional<std::filesystem::path> FindInDirectory(
    const std::filesystem::path& directory)
{
#ifdef _WIN32
    const std::filesystem::path candidates[] = {
        directory / "clangd.exe", directory / "clangd"
    };
#else
    const std::filesystem::path candidates[] = {directory / "clangd"};
#endif
    for (const auto& candidate : candidates)
        if (IsUsableExecutable(candidate))
            return std::filesystem::absolute(candidate).lexically_normal();
    return std::nullopt;
}
} // namespace

std::optional<std::filesystem::path> ClangdDiscovery::Find(
    std::string_view explicitPath, std::string_view searchPath)
{
    if (!explicitPath.empty())
    {
        for (const auto& candidate : ExecutableCandidates(
            PathFromUtf8(explicitPath)))
            if (IsUsableExecutable(candidate))
                return std::filesystem::absolute(candidate).lexically_normal();
    }

#ifdef _WIN32
    constexpr char separator = ';';
#else
    constexpr char separator = ':';
#endif
    std::size_t start = 0;
    while (start <= searchPath.size())
    {
        const std::size_t end = searchPath.find(separator, start);
        const std::string_view entry = searchPath.substr(
            start, end == std::string_view::npos ? searchPath.size() - start : end - start);
        if (!entry.empty())
        {
            if (const auto found = FindInDirectory(PathFromUtf8(entry)))
                return found;
        }
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    return std::nullopt;
}
} // namespace ember
