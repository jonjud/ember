#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

namespace ember
{
// Locates an optional external clangd executable without adding LLVM/Clang
// to EMBER's build or runtime dependencies. Explicit override wins over PATH.
class ClangdDiscovery
{
public:
    [[nodiscard]] static std::optional<std::filesystem::path> Find(
        std::string_view explicitPath, std::string_view searchPath);
};
} // namespace ember
