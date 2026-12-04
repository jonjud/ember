#include "Editor/LspMessageCodec.hpp"
#include "Editor/LspProcess.hpp"
#include "Editor/ClangdSession.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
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
    else { std::cout << "[PASS] " << message << '\n'; }
}

int RunFakeServer()
{
    bool progressCreated = false;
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
        const std::string method = request.value("method", std::string{});
        std::cerr << "[FAKE LSP] received " << method << '\n';
        nlohmann::json outgoing;

        if (method == "initialize")
        {
            outgoing = {
                {"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", {{"capabilities", {{"callHierarchyProvider", true}, {"typeHierarchyProvider", true}, {"documentLinkProvider", true}}}}}
            };
        }
        else if (method == "textDocument/didOpen")
        {
            const std::string uri = request.at("params").at("textDocument").at("uri");
            const nlohmann::json range = {
                {"start", {{"line", 0}, {"character", 0}}},
                {"end", {{"line", 0}, {"character", 1}}}
            };
            const nlohmann::json diagnostic = {
                {"range", range}, {"severity", 1}, {"message", "fixture diagnostic"}
            };
            const auto sendNotification = [](const nlohmann::json& message) {
                std::string frame;
                if (!ember::LspMessageCodec::Encode(message, frame)) return false;
                std::cout.write(frame.data(), static_cast<std::streamsize>(frame.size()));
                std::cout.flush();
                return true;
            };
            if (!progressCreated)
            {
                const std::string token = "fixture-index-token";
                const nlohmann::json createProgress = {
                    {"jsonrpc", "2.0"}, {"id", 99},
                    {"method", "window/workDoneProgress/create"},
                    {"params", {{"token", token}}}
                };
                std::string createFrame;
                if (!ember::LspMessageCodec::Encode(createProgress, createFrame)) return 9;
                std::cout.write(createFrame.data(), static_cast<std::streamsize>(createFrame.size()));
                std::cout.flush();
                std::string responseHeader;
                std::size_t responseLength = 0;
                bool hasLength = false;
                while (std::getline(std::cin, responseHeader))
                {
                    if (!responseHeader.empty() && responseHeader.back() == '\r') responseHeader.pop_back();
                    if (responseHeader.empty()) break;
                    constexpr std::string_view prefix = "Content-Length:";
                    if (responseHeader.starts_with(prefix))
                    {
                        responseLength = static_cast<std::size_t>(std::stoull(responseHeader.substr(prefix.size())));
                        hasLength = true;
                    }
                }
                if (!hasLength || responseLength > ember::LspMessageCodec::MaxBodyBytes) return 10;
                std::string responseBody(responseLength, '\0');
                std::cin.read(responseBody.data(), static_cast<std::streamsize>(responseLength));
                if (!std::cin || !nlohmann::json::parse(responseBody).contains("result")) return 11;
                if (!sendNotification({
                    {"jsonrpc", "2.0"}, {"method", "$/progress"},
                    {"params", {{"token", token}, {"value", {
                        {"kind", "begin"}, {"title", "Indexing"}, {"percentage", 0}
                    }}}}
                })) return 6;
                if (!sendNotification({
                    {"jsonrpc", "2.0"}, {"method", "$/progress"},
                    {"params", {{"token", token}, {"value", {
                        {"kind", "report"}, {"message", "2/2"}, {"percentage", 100}
                    }}}}
                })) return 7;
                if (!sendNotification({
                    {"jsonrpc", "2.0"}, {"method", "$/progress"},
                    {"params", {{"token", token}, {"value", {{"kind", "end"}}}}}
                })) return 8;
                progressCreated = true;
            }
            outgoing = {
                {"jsonrpc", "2.0"}, {"method", "textDocument/publishDiagnostics"},
                {"params", {{"uri", uri}, {"diagnostics", nlohmann::json::array({diagnostic})}}}
            };
        }
        else if (method == "textDocument/documentLink")
        {
            const std::string uri = request.at("params").at("textDocument").at("uri");
            if (uri.ends_with("/timeout.cpp"))
                continue;
            if (uri.ends_with("/malformed.cpp"))
            {
                nlohmann::json malformedLink = nlohmann::json::object();
                malformedLink["range"] = "not-a-range";
                malformedLink["target"] = "file:///fixture/invalid.hpp";
                outgoing = {
                    {"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"result", nlohmann::json::array({malformedLink})}
                };
            }
            else
            {
                const nlohmann::json range = {
                    {"start", {{"line", 0}, {"character", 0}}},
                    {"end", {{"line", 0}, {"character", 20}}}
                };
                outgoing = {{"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"result", nlohmann::json::array({{{"range", range}, {"target", "file:///fixture/good.hpp"}}})}};
            }
        }
        else if (method == "textDocument/prepareCallHierarchy")
        {
            const std::string uri = request.at("params").at("textDocument").at("uri");
            const nlohmann::json range = {
                {"start", {{"line", 0}, {"character", 0}}},
                {"end", {{"line", 0}, {"character", 10}}}
            };
            const nlohmann::json item = {
                {"name", "selectedFunction"}, {"kind", 12}, {"uri", uri},
                {"range", range}, {"selectionRange", range}
            };
            const bool singleItemResult =
                request.at("params").at("position").value("line", 0) == 1;
            outgoing = {
                {"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", singleItemResult ? item : nlohmann::json::array({item})}
            };
        }
        else if (method == "textDocument/prepareTypeHierarchy")
        {
            const std::string uri = request.at("params").at("textDocument").at("uri");
            const nlohmann::json range = {
                {"start", {{"line", 0}, {"character", 0}}},
                {"end", {{"line", 0}, {"character", 6}}}
            };
            const nlohmann::json item = {
                {"name", "Animal"}, {"kind", 5}, {"uri", uri},
                {"range", range}, {"selectionRange", range},
                {"data", {{"opaque", "fixture-token"}}}
            };
            outgoing = {{"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", nlohmann::json::array({item})}};
        }
        else if (method == "typeHierarchy/supertypes")
        {
            const auto item = request.at("params").at("item");
            if (item.value("name", std::string{}) == "errorTypeHierarchy")
                outgoing = {{"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"error", {{"code", -32603}, {"message", "fixture type hierarchy failure"}}}};
            else
            {
                if (item.at("data").value("opaque", std::string{}) != "fixture-token") return 12;
                auto base = item; base["name"] = "Base";
                outgoing = {{"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"result", nlohmann::json::array({base})}};
            }
        }
        else if (method == "typeHierarchy/subtypes")
        {
            const auto item = request.at("params").at("item");
            if (item.at("data").value("opaque", std::string{}) != "fixture-token") return 13;
            auto derived = item; derived["name"] = "Derived";
            outgoing = {{"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", nlohmann::json::array({derived})}};
        }
        else if (method == "callHierarchy/incomingCalls")
        {
            const auto item = request.at("params").at("item");
            if (item.value("name", std::string{}) == "timeoutIncoming") continue;
            if (item.value("name", std::string{}) == "exitIncoming") return 0;
            if (item.value("name", std::string{}) == "malformedIncoming")
            {
                std::cout << "Malformed-Header\r\n\r\n{}";
                std::cout.flush();
                continue;
            }
            if (item.value("name", std::string{}) == "errorIncoming")
            {
                outgoing = {
                    {"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"error", {{"code", -32603}, {"message", "fixture incoming failure"}}}
                };
            }
            else
            {
                const nlohmann::json caller = {
                    {"name", "callerFunction"}, {"kind", 12}, {"uri", item.at("uri")},
                    {"range", item.at("range")}, {"selectionRange", item.at("selectionRange")}
                };
                const nlohmann::json call = {
                    {"from", caller},
                    {"fromRanges", nlohmann::json::array({item.at("selectionRange")})}
                };
                outgoing = {
                    {"jsonrpc", "2.0"}, {"id", request.at("id")},
                    {"result", nlohmann::json::array({call})}
                };
            }
        }
        else if (method == "callHierarchy/outgoingCalls")
        {
            const auto item = request.at("params").at("item");
            const nlohmann::json callee = {
                {"name", "calleeFunction"}, {"kind", 12}, {"uri", item.at("uri")},
                {"range", item.at("range")}, {"selectionRange", item.at("selectionRange")}
            };
            const nlohmann::json call = {
                {"to", callee},
                {"fromRanges", nlohmann::json::array({item.at("selectionRange")})}
            };
            outgoing = {
                {"jsonrpc", "2.0"}, {"id", request.at("id")},
                {"result", nlohmann::json::array({call})}
            };
        }

        if (!outgoing.is_null())
        {
            std::string frame;
            if (!ember::LspMessageCodec::Encode(outgoing, frame)) return 5;
            std::cout.write(frame.data(), static_cast<std::streamsize>(frame.size()));
            std::cout.flush();
        }
    }
}
}

int main(int argc, char** argv)
{
    if (std::find_if(argv + 1, argv + argc, [](const char* arg) {
        return std::string_view(arg) == "--fake-clangd";
    }) != argv + argc)
    {
#ifdef _WIN32
        (void)_setmode(_fileno(stdin), _O_BINARY);
        (void)_setmode(_fileno(stdout), _O_BINARY);
#endif
        try
        {
            return RunFakeServer();
        }
        catch (const std::exception& exception)
        {
            std::cerr << "[FAKE LSP ERROR] " << exception.what() << '\n';
            return 99;
        }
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
                received = message["result"]["capabilities"].value("callHierarchyProvider", false);
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Check(received, "receives initialize result and negotiated call-hierarchy capability");
    process.Stop();
    Check(!process.IsRunning(), "stops and reaps the child process cleanly");

    const auto fixtureRoot = std::filesystem::temp_directory_path() / "ember-clangd-session-fixture";
    std::error_code fixtureError;
    std::filesystem::remove_all(fixtureRoot, fixtureError);
    std::filesystem::create_directories(fixtureRoot, fixtureError);
    const auto sourcePath = fixtureRoot / "sample.cpp";
    const auto timeoutSourcePath = fixtureRoot / "timeout.cpp";
    const auto malformedSourcePath = fixtureRoot / "malformed.cpp";
    const auto databasePath = fixtureRoot / "compile_commands.json";
    {
        std::ofstream source(sourcePath, std::ios::binary);
        source << "int main() { return 0; }\n";
        std::ofstream timeoutSource(timeoutSourcePath, std::ios::binary);
        timeoutSource << "int timeoutFixture() { return 0; }\n";
        std::ofstream malformedSource(malformedSourcePath, std::ios::binary);
        malformedSource << "int malformedFixture() { return 0; }\n";
        std::ofstream database(databasePath, std::ios::binary);
        database << nlohmann::json::array({
            {{"directory", fixtureRoot.string()}, {"file", "sample.cpp"},
             {"arguments", nlohmann::json::array({"clang++", "-c", "sample.cpp"})}}
        }).dump();
    }

    ember::ClangdSession session;
    Check(session.Start(executable, fixtureRoot, databasePath, {"--fake-clangd"}),
        "starts clangd session using the selected compilation database");
    const auto pumpUntil = [&](const auto& predicate) {
        for (int attempt = 0; attempt < 700 && !predicate(); ++attempt)
        {
            if (!session.Pump()) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return predicate();
    };

    Check(pumpUntil([&] {
        return session.GetState() == ember::ClangdSession::State::Ready && session.HasDiagnostics();
    }), "initializes LSP, opens the first translation unit and receives diagnostics");
    Check(session.GetDiagnostics().size() == 1,
        "collects publishDiagnostics for the opened translation unit");
    Check(session.GetIndexingState() == ember::ClangdSession::IndexingState::Complete &&
        session.GetIndexingPercentage() == 100 &&
        session.GetIndexingMessage() == "2/2",
        "tracks clangd background-index begin, report and end progress notifications");
    Check(session.SupportsCallHierarchy(), "detects call-hierarchy capability from server initialization");
    Check(session.SupportsTypeHierarchy(), "detects type-hierarchy capability from server initialization");
    Check(session.SupportsDocumentLinks(), "detects document-link capability from server initialization");
    Check(session.RequestDocumentLinks(sourcePath), "requests document links for an opened source document");
    Check(pumpUntil([&] { return session.AreDocumentLinksComplete(); }),
        "receives a document-link response from the fake language server");
    Check(session.GetDocumentLinks().size() == 1 &&
        session.GetDocumentLinks()[0].value("target", std::string{}) == "file:///fixture/good.hpp",
        "stores validated document-link target and source range");
    Check(session.GetDocumentLinksUri().starts_with("file://"),
        "retains the URI whose document-link query completed");
    Check(session.RequestDocumentLinks(malformedSourcePath),
        "starts a document-link query with a deliberately malformed response");
    Check(pumpUntil([&] { return session.AreDocumentLinksComplete(); }),
        "completes the malformed document-link response");
    if (!session.GetDocumentLinks().empty() ||
        session.GetDocumentLinksError().find("malformed") == std::string::npos)
        std::cerr << "[INFO] Malformed document-link payload outcome: links="
                  << session.GetDocumentLinks().dump() << " error="
                  << session.GetDocumentLinksError() << "\n";
    Check(session.GetDocumentLinks().empty() &&
        session.GetDocumentLinksError().find("malformed") != std::string::npos,
        "rejects malformed document-link items instead of exposing invalid graph data");
    const bool timeoutRequestStarted = session.RequestDocumentLinks(timeoutSourcePath);
    if (!timeoutRequestStarted)
        std::cerr << "[INFO] Timeout document-link request was rejected: "
                  << session.GetDocumentLinksError() << "\n";
    Check(timeoutRequestStarted,
        "starts a document-link query that intentionally never responds");
    const auto documentLinkTimeoutDeadline = std::chrono::steady_clock::now() +
        std::chrono::seconds(18);
    while (!session.AreDocumentLinksComplete() &&
        std::chrono::steady_clock::now() < documentLinkTimeoutDeadline)
    {
        if (!session.Pump()) break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Check(session.AreDocumentLinksComplete(),
        "completes a stalled document-link query after its request timeout");
    Check(session.GetDocumentLinksError().find("timed out") != std::string::npos,
        "reports a clear timeout error for a stalled document-link query");
    Check(session.RequestTypeHierarchy(0, 0), "sends prepareTypeHierarchy for a source position");
    Check(pumpUntil([&] { return session.IsTypeHierarchyComplete(); }), "receives prepareTypeHierarchy result");
    Check(session.GetTypeHierarchyItems().size() == 1 &&
        session.GetTypeHierarchyItems()[0].value("name", std::string{}) == "Animal",
        "stores a prepared TypeHierarchyItem");
    if (!session.GetTypeHierarchyItems().empty())
    {
        const auto typeItem = session.GetTypeHierarchyItems()[0];
        Check(session.RequestSupertypes(typeItem), "sends typeHierarchy/supertypes with the opaque server item");
        Check(session.RequestSubtypes(typeItem), "sends typeHierarchy/subtypes with the opaque server item");
        Check(pumpUntil([&] { return session.AreSupertypesComplete() && session.AreSubtypesComplete(); }),
            "receives direct base and derived type relationships");
        Check(session.GetSupertypes().size() == 1 && session.GetSupertypes()[0].value("name", std::string{}) == "Base",
            "stores direct supertype results");
        Check(session.GetSubtypes().size() == 1 && session.GetSubtypes()[0].value("name", std::string{}) == "Derived",
            "stores direct subtype results");
        auto failingTypeItem = typeItem;
        failingTypeItem["name"] = "errorTypeHierarchy";
        Check(session.RequestSupertypes(failingTypeItem), "starts a supertype request that returns an LSP error");
        Check(pumpUntil([&] { return session.AreSupertypesComplete(); }), "completes failed supertype request");
        Check(!session.GetSupertypesError().empty() && session.GetSubtypesError().empty(),
            "isolates supertype and subtype query errors");
    }

    Check(session.RequestCallHierarchy(0, 5), "sends prepareCallHierarchy for a source position");
    Check(pumpUntil([&] { return session.IsCallHierarchyComplete(); }),
        "receives prepareCallHierarchy result");
    if (session.GetCallHierarchyItems().empty())
    {
        Check(false, "call hierarchy preparation produced an item before indexing it");
        session.Stop();
        std::filesystem::remove_all(fixtureRoot, fixtureError);
        return 1;
    }
    Check(session.GetCallHierarchyItems()[0].value("name", std::string{}) == "selectedFunction",
        "stores the prepared call-hierarchy item");
    const auto item = session.GetCallHierarchyItems()[0];

    Check(session.RequestCallHierarchy(1, 5),
        "requests a second call hierarchy position for single-item response coverage");
    Check(pumpUntil([&] { return session.IsCallHierarchyComplete(); }),
        "receives a single-item call-hierarchy response");
    Check(session.GetCallHierarchyItems().size() == 1 &&
        session.GetCallHierarchyItems()[0].value("name", std::string{}) == "selectedFunction",
        "normalizes a single CallHierarchyItem response into the item list");

    Check(session.RequestIncomingCalls(item), "sends callHierarchy/incomingCalls for a prepared item");
    Check(pumpUntil([&] { return session.AreIncomingCallsComplete(); }),
        "receives incoming call relationships");
    Check(session.GetIncomingCalls().size() == 1 &&
        session.GetIncomingCalls()[0]["from"].value("name", std::string{}) == "callerFunction",
        "stores incoming caller and source ranges");

    Check(session.RequestOutgoingCalls(item), "sends callHierarchy/outgoingCalls for a prepared item");
    Check(pumpUntil([&] { return session.AreOutgoingCallsComplete(); }),
        "receives outgoing call relationships");
    Check(session.GetOutgoingCalls().size() == 1 &&
        session.GetOutgoingCalls()[0]["to"].value("name", std::string{}) == "calleeFunction",
        "stores outgoing callee and source ranges");

    auto failingItem = item;
    failingItem["name"] = "errorIncoming";
    Check(session.RequestIncomingCalls(failingItem), "starts incoming query returning an LSP error");
    Check(pumpUntil([&] { return session.AreIncomingCallsComplete(); }), "completes failed incoming query");
    Check(!session.GetIncomingCallsError().empty() && session.GetOutgoingCallsError().empty(),
        "isolates incoming and outgoing query errors");

    auto timeoutItem = item;
    timeoutItem["name"] = "timeoutIncoming";
    Check(session.RequestIncomingCalls(timeoutItem), "starts an incoming query that intentionally never responds");
    Check(pumpUntil([&] { return session.AreIncomingCallsComplete(); }),
        "completes a stalled incoming query after its request timeout");
    Check(session.GetIncomingCallsError().find("timed out") != std::string::npos,
        "reports a clear timeout error for the stalled request");

    auto exitingItem = item;
    exitingItem["name"] = "exitIncoming";
    Check(session.RequestIncomingCalls(exitingItem),
        "starts an incoming query before the fake clangd process exits");
    Check(pumpUntil([&] { return session.GetState() == ember::ClangdSession::State::Failed; }),
        "detects clangd process exit while an incoming request is pending");
    Check(session.AreIncomingCallsComplete() &&
        session.GetIncomingCallsError().find("exited unexpectedly") != std::string::npos,
        "completes pending incoming query with a process-exit error");

    // The previous process-exit scenario intentionally leaves its session failed.
    // Use a fresh session so the malformed-frame response arrives while a request
    // is genuinely pending and can exercise FailPendingRequests().
    ember::ClangdSession malformedSession;
    Check(malformedSession.Start(executable, fixtureRoot, databasePath, {"--fake-clangd"}),
        "starts a fresh session for malformed-frame regression coverage");
    const auto pumpMalformedUntil = [&](const auto& predicate) {
        for (int attempt = 0; attempt < 700 && !predicate(); ++attempt)
        {
            if (!malformedSession.Pump()) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        return predicate();
    };
    Check(pumpMalformedUntil([&] {
        return malformedSession.GetState() == ember::ClangdSession::State::Ready &&
            malformedSession.HasDiagnostics();
    }), "initializes the fresh session before the malformed-frame query");
    Check(malformedSession.RequestCallHierarchy(0, 5),
        "prepares a call-hierarchy item for the malformed-frame query");
    Check(pumpMalformedUntil([&] { return malformedSession.IsCallHierarchyComplete(); }),
        "receives the call-hierarchy item in the fresh session");
    if (!malformedSession.GetCallHierarchyItems().empty())
    {
        auto malformedItem = malformedSession.GetCallHierarchyItems()[0];
        malformedItem["name"] = "malformedIncoming";
        Check(malformedSession.RequestIncomingCalls(malformedItem),
            "starts an incoming query before the fake clangd sends a malformed LSP frame");
        Check(pumpMalformedUntil([&] {
            return malformedSession.GetState() == ember::ClangdSession::State::Failed;
        }), "fails the session when the LSP transport receives malformed framing");
        Check(malformedSession.AreIncomingCallsComplete() &&
            malformedSession.GetIncomingCallsError().find("Malformed LSP header field") != std::string::npos,
            "completes the pending incoming query with the framing error");
    }
    malformedSession.Stop();

    session.Stop();
    std::filesystem::remove_all(fixtureRoot, fixtureError);
    return failures == 0 ? 0 : 1;
}
