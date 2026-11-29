#include "Editor/LspMessageCodec.hpp"
#include "Editor/LspProcess.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\n';
}

int RunFakeServer()
{
    for (;;)
    {
        std::string line;
        std::size_t length = 0;
        bool foundLength = false;
        while (std::getline(std::cin, line))
        {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) break;
            constexpr std::string_view prefix = "Content-Length:";
            if (line.starts_with(prefix))
            {
                try { length = static_cast<std::size_t>(std::stoull(line.substr(prefix.size()))); }
                catch (...) { return 2; }
                foundLength = true;
            }
        }
        if (!std::cin || !foundLength) return 0;
        if (length > ember::LspMessageCodec::MaxBodyBytes) return 3;
        std::string body(length, '\0');
        std::cin.read(body.data(), static_cast<std::streamsize>(length));
        if (static_cast<std::size_t>(std::cin.gcount()) != length) return 4;
        const auto request = nlohmann::json::parse(body);
        if (request.value("method", std::string{}) == "initialize")
        {
            const nlohmann::json response = {
                {"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", {{"capabilities", {{"callHierarchyProvider", true}}}}}
            };
            std::string frame;
            if (!ember::LspMessageCodec::Encode(response, frame)) return 5;
            std::cout.write(frame.data(), static_cast<std::streamsize>(frame.size()));
            std::cout.flush();
        }
    }
}
}

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--fake-clangd")
    {
#ifdef _WIN32
        // LSP framing is byte-oriented. Avoid Windows CRT newline translation
        // on the child process pipes.
        (void)_setmode(_fileno(stdin), _O_BINARY);
        (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
        return RunFakeServer();
    }

    ember::LspProcess process;
    const auto executable = std::filesystem::absolute(argv[0]);
    Check(process.Start(executable, {"--fake-clangd"}),
        "starts an isolated child process with redirected stdio");
    if (!process.IsRunning())
    {
        Check(false, "child process remains available for LSP requests");
        return 1;
    }

    const nlohmann::json initialize = {
        {"jsonrpc", "2.0"}, {"id", 1}, {"method", "initialize"},
        {"params", {{"processId", nullptr}, {"capabilities", nlohmann::json::object()}}}
    };
    std::string request;
    Check(ember::LspMessageCodec::Encode(initialize, request) && process.Write(request),
        "sends an LSP initialize request over child stdin");

    ember::LspMessageCodec codec;
    bool received = false;
    for (int attempt = 0; attempt < 200 && !received; ++attempt)
    {
        std::string bytes;
        if (!process.ReadAvailable(bytes)) break;
        for (const auto& message : codec.Feed(bytes))
        {
            if (message.value("id", 0) == 1 && message.contains("result"))
            {
                received = message["result"]["capabilities"]
                    .value("callHierarchyProvider", false);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Check(received, "receives initialize result and negotiated call-hierarchy capability");
    process.Stop();
    Check(!process.IsRunning(), "stops and reaps the child process cleanly");
    return failures == 0 ? 0 : 1;
}
