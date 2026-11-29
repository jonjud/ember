#pragma once

#include <nlohmann/json.hpp>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace ember
{
// Incremental JSON-RPC/LSP framing codec. It owns no process or transport;
// callers feed bytes from stdin/stdout and handle process lifetime separately.
class LspMessageCodec
{
public:
    static constexpr std::size_t MaxHeaderBytes = 8U * 1024U;
    static constexpr std::size_t MaxBodyBytes = 8U * 1024U * 1024U;

    [[nodiscard]] static bool Encode(const nlohmann::json& message,
        std::string& framedMessage, std::string* error = nullptr);

    // Feed arbitrary byte chunks. Complete JSON object messages are returned
    // in order; incomplete frames remain buffered for the next call.
    [[nodiscard]] std::vector<nlohmann::json> Feed(std::string_view bytes);
    [[nodiscard]] const std::string& GetError() const noexcept { return m_error; }
    [[nodiscard]] bool HasError() const noexcept { return !m_error.empty(); }
    void Reset() noexcept;

private:
    std::string m_buffer;
    std::string m_error;
};
} // namespace ember
