#include "Editor/LspMessageCodec.hpp"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <limits>

namespace ember
{
namespace
{
std::string_view Trim(std::string_view value)
{
    while (!value.empty() && (value.front() == ' ' || value.front() == '\t'))
        value.remove_prefix(1);
    while (!value.empty() && (value.back() == ' ' || value.back() == '\t'))
        value.remove_suffix(1);
    return value;
}

bool EqualsIgnoreCase(std::string_view left, std::string_view right)
{
    if (left.size() != right.size()) return false;
    for (std::size_t i = 0; i < left.size(); ++i)
    {
        const auto a = static_cast<unsigned char>(left[i]);
        const auto b = static_cast<unsigned char>(right[i]);
        if (std::tolower(a) != std::tolower(b)) return false;
    }
    return true;
}

void SetError(std::string& destination, std::string message)
{
    if (destination.empty()) destination = std::move(message);
}
} // namespace

bool LspMessageCodec::Encode(const nlohmann::json& message,
    std::string& framedMessage, std::string* error)
{
    framedMessage.clear();
    if (error != nullptr) error->clear();
    if (!message.is_object())
    {
        if (error != nullptr) *error = "LSP message must be a JSON object.";
        return false;
    }

    try
    {
        const std::string body = message.dump();
        if (body.size() > MaxBodyBytes)
        {
            if (error != nullptr) *error = "LSP message body exceeds the configured limit.";
            return false;
        }
        framedMessage.reserve(body.size() + 32U);
        framedMessage = "Content-Length: " + std::to_string(body.size()) +
            "\r\n\r\n" + body;
        return true;
    }
    catch (const std::exception& exception)
    {
        if (error != nullptr)
            *error = std::string("Could not serialize LSP message: ") + exception.what();
        return false;
    }
}

std::vector<nlohmann::json> LspMessageCodec::Feed(std::string_view bytes)
{
    std::vector<nlohmann::json> messages;
    if (HasError()) return messages;

    if (bytes.size() > MaxHeaderBytes + MaxBodyBytes ||
        m_buffer.size() > MaxHeaderBytes + MaxBodyBytes - bytes.size())
    {
        SetError(m_error, "LSP receive buffer exceeds the configured limit.");
        m_buffer.clear();
        return messages;
    }
    m_buffer.append(bytes.data(), bytes.size());

    for (;;)
    {
        const std::size_t headerEnd = m_buffer.find("\r\n\r\n");
        if (headerEnd == std::string::npos)
        {
            if (m_buffer.size() > MaxHeaderBytes)
                SetError(m_error, "LSP header exceeds the configured limit.");
            break;
        }
        if (headerEnd > MaxHeaderBytes)
        {
            SetError(m_error, "LSP header exceeds the configured limit.");
            break;
        }

        const std::string_view header(m_buffer.data(), headerEnd);
        std::size_t contentLength = 0;
        bool foundLength = false;
        std::size_t lineStart = 0;
        while (lineStart <= header.size())
        {
            const std::size_t lineEnd = header.find("\r\n", lineStart);
            const std::size_t end = lineEnd == std::string_view::npos
                ? header.size() : lineEnd;
            const std::string_view line = header.substr(lineStart, end - lineStart);
            const std::size_t colon = line.find(':');
            if (colon == std::string_view::npos)
            {
                SetError(m_error, "Malformed LSP header field.");
                break;
            }
            const std::string_view name = Trim(line.substr(0, colon));
            const std::string_view value = Trim(line.substr(colon + 1));
            if (EqualsIgnoreCase(name, "Content-Length"))
            {
                if (foundLength || value.empty())
                {
                    SetError(m_error, "LSP header must contain exactly one Content-Length.");
                    break;
                }
                std::size_t parsed = 0;
                const auto result = std::from_chars(
                    value.data(), value.data() + value.size(), parsed);
                if (result.ec != std::errc{} || result.ptr != value.data() + value.size())
                {
                    SetError(m_error, "LSP Content-Length must be a non-negative integer.");
                    break;
                }
                contentLength = parsed;
                foundLength = true;
            }
            if (lineEnd == std::string_view::npos) break;
            lineStart = lineEnd + 2;
        }
        if (HasError()) break;
        if (!foundLength)
        {
            SetError(m_error, "LSP header is missing Content-Length.");
            break;
        }
        if (contentLength > MaxBodyBytes)
        {
            SetError(m_error, "LSP message body exceeds the configured limit.");
            break;
        }

        const std::size_t bodyStart = headerEnd + 4;
        if (m_buffer.size() - bodyStart < contentLength) break;
        try
        {
            auto message = nlohmann::json::parse(
                m_buffer.data() + bodyStart,
                m_buffer.data() + bodyStart + contentLength);
            if (!message.is_object())
            {
                SetError(m_error, "LSP message body must be a JSON object.");
                break;
            }
            messages.push_back(std::move(message));
        }
        catch (const std::exception& exception)
        {
            SetError(m_error, std::string("Invalid LSP JSON message: ") + exception.what());
            break;
        }
        m_buffer.erase(0, bodyStart + contentLength);
    }

    if (HasError()) m_buffer.clear();
    return messages;
}

void LspMessageCodec::Reset() noexcept
{
    m_buffer.clear();
    m_error.clear();
}
} // namespace ember
