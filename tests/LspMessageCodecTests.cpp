#include "Editor/LspMessageCodec.hpp"

#include <iostream>
#include <string>
#include <vector>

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
    using ember::LspMessageCodec;
    const nlohmann::json first = {
        {"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
        {"params", {{"processId", nullptr}}}
    };
    const nlohmann::json second = {
        {"jsonrpc", "2.0"}, {"method", "initialized"}, {"params", nlohmann::json::object()}
    };

    std::string frameOne;
    std::string frameTwo;
    std::string error;
    Check(LspMessageCodec::Encode(first, frameOne, &error),
        "encodes a JSON-RPC object with byte-accurate Content-Length");
    Check(error.empty() && frameOne.starts_with("Content-Length: "),
        "emits the standard LSP header delimiter");

    Check(LspMessageCodec::Encode(second, frameTwo, &error),
        "encodes a notification message");

    LspMessageCodec codec;
    const std::size_t split = frameOne.size() / 2;
    auto messages = codec.Feed(std::string_view(frameOne).substr(0, split));
    Check(messages.empty() && !codec.HasError(),
        "retains an incomplete header or body across input chunks");
    std::string remaining(frameOne.substr(split));
    remaining += frameTwo;
    messages = codec.Feed(remaining);
    Check(messages.size() == 2,
        "decodes multiple complete messages from one input chunk");
    Check(messages.size() == 2 && messages[0] == first && messages[1] == second,
        "preserves JSON-RPC payloads and message ordering");

    codec.Reset();
    const std::string lowerCaseHeader =
        "content-length: 7\r\nContent-Type: application/vscode-jsonrpc; charset=utf-8\r\n\r\n{}   ";
    messages = codec.Feed(lowerCaseHeader);
    Check(messages.size() == 1 && messages[0].is_object(),
        "accepts case-insensitive headers and optional Content-Type");

    codec.Reset();
    messages = codec.Feed("Content-Length: 2\r\n\r\n[]");
    Check(messages.empty() && codec.HasError(),
        "rejects non-object JSON payloads");

    codec.Reset();
    messages = codec.Feed("Content-Length: 1\r\nContent-Length: 1\r\n\r\n{}");
    Check(messages.empty() && codec.HasError(),
        "rejects duplicate Content-Length headers");

    codec.Reset();
    messages = codec.Feed("X-Header: value\r\n\r\n{}");
    Check(messages.empty() && codec.HasError(),
        "rejects headers without Content-Length");

    codec.Reset();
    messages = codec.Feed("Content-Length: nope\r\n\r\n{}");
    Check(messages.empty() && codec.HasError(),
        "rejects malformed Content-Length values");

    codec.Reset();
    messages = codec.Feed("Content-Length: 2\r\n\r\n{]");
    Check(messages.empty() && codec.HasError(),
        "rejects malformed JSON payloads");

    codec.Reset();
    Check(!LspMessageCodec::Encode(nlohmann::json::array(), frameOne, &error) &&
        !error.empty(), "refuses to encode non-object JSON values");

    codec.Reset();
    messages = codec.Feed("Content-Length: 999999999\r\n\r\n");
    Check(messages.empty() && codec.HasError(),
        "rejects oversized message bodies before buffering them");

    codec.Reset();
    messages = codec.Feed("Content-Length: 2\r\n\r\n{}");
    Check(messages.size() == 1 && !codec.HasError(),
        "reset clears previous protocol errors and accepts new messages");

    return failures == 0 ? 0 : 1;
}
