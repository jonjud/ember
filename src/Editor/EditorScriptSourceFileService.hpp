#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace ember
{
class EditorScriptSourceFileService
{
public:
    static constexpr std::size_t MaxSourceBytes = 64U * 1024U - 1U;

    [[nodiscard]] static std::optional<std::string> Read(
        const std::filesystem::path& path, std::string* error = nullptr);

    // Refuses to overwrite external changes and uses EMBER's atomic file writer.
    [[nodiscard]] static bool SaveIfUnchanged(
        const std::filesystem::path& path, std::string_view original,
        std::string_view edited, std::string* error = nullptr);
};
} // namespace ember
