#include "Editor/ClangdDiscovery.hpp"
#include "Editor/ClangdSession.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

namespace
{
int failures = 0;

void Check(bool condition, const char* message)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << message << '\n';
    }
}

std::string EnvironmentValue(const char* name)
{
    const char* value = std::getenv(name);
    return value ? value : "";
}

template <typename Predicate>
bool PumpUntil(ember::ClangdSession& session, Predicate predicate,
    std::chrono::seconds timeout)
{
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (!predicate() && std::chrono::steady_clock::now() < deadline)
    {
        if (!session.Pump())
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return predicate();
}
} // namespace

int main()
{
    const std::string explicitPath = EnvironmentValue("EMBER_CLANGD_PATH");
    const std::string searchPath = EnvironmentValue("PATH");
    const auto clangd = ember::ClangdDiscovery::Find(explicitPath, searchPath);
    if (!clangd)
    {
        std::cout << "[SKIP] clangd integration test: clangd not found. "
                     "Set EMBER_CLANGD_PATH or add clangd to PATH to enable it.\n";
        return 77;
    }

    std::cout << "[INFO] Using clangd: " << clangd->string() << '\n';
    const auto fixtureRoot = std::filesystem::temp_directory_path() /
        ("ember-clangd-integration-" +
            std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code error;
    std::filesystem::create_directories(fixtureRoot, error);
    if (error)
    {
        std::cerr << "[FAIL] Could not create clangd fixture directory: "
                  << error.message() << '\n';
        return 1;
    }

    const auto sourcePath = fixtureRoot / "call_hierarchy.cpp";
    const auto databasePath = fixtureRoot / "compile_commands.json";
    {
        std::ofstream source(sourcePath, std::ios::binary);
        source << "int callee() { return 7; }\n"
                  "int caller() { return callee(); }\n";
        std::ofstream database(databasePath, std::ios::binary);
        database << nlohmann::json::array({
            {
                {"directory", fixtureRoot.string()},
                {"file", sourcePath.string()},
                {"arguments", nlohmann::json::array({
                    "clang++", "-std=c++20", "-c", sourcePath.string(), "-o", "fixture.o"
                })}
            }
        }).dump(2);
        if (!source || !database)
        {
            std::cerr << "[FAIL] Could not write clangd fixture files.\n";
            std::filesystem::remove_all(fixtureRoot, error);
            return 1;
        }
    }

    ember::ClangdSession session;
    Check(session.Start(*clangd, fixtureRoot, databasePath),
        "starts the discovered clangd process with a temporary compilation database");

    if (session.GetState() != ember::ClangdSession::State::Failed)
    {
        Check(PumpUntil(session, [&] {
            return session.GetState() == ember::ClangdSession::State::Ready;
        }, std::chrono::seconds(20)),
            "completes the real clangd LSP initialize handshake and opens the translation unit");

        if (session.GetState() == ember::ClangdSession::State::Ready)
        {
            Check(session.SupportsCallHierarchy(),
                "real clangd advertises call-hierarchy capability");

            Check(session.RequestCallHierarchy(1, 5),
                "requests call hierarchy at the caller function in the fixture");

            const bool prepared = PumpUntil(session, [&] {
                return session.IsCallHierarchyComplete();
            }, std::chrono::seconds(7));
            Check(prepared, "real clangd returns a call-hierarchy preparation result");

            nlohmann::json callerItem;
            if (prepared)
            {
                for (const auto& item : session.GetCallHierarchyItems())
                {
                    if (item.is_object() &&
                        item.value("name", std::string{}) == "caller")
                    {
                        callerItem = item;
                        break;
                    }
                }
            }
            Check(!callerItem.is_null(),
                "call-hierarchy preparation resolves the caller symbol");

            if (!callerItem.is_null())
            {
                Check(session.RequestOutgoingCalls(callerItem),
                    "requests outgoing calls for the resolved caller symbol");

                const bool outgoingReady = PumpUntil(session, [&] {
                    return session.AreOutgoingCallsComplete();
                }, std::chrono::seconds(7));
                Check(outgoingReady,
                    "real clangd returns outgoing call relationships");

                bool foundCallee = false;
                if (outgoingReady)
                {
                    for (const auto& call : session.GetOutgoingCalls())
                    {
                        if (call.is_object() && call.contains("to") &&
                            call["to"].is_object() &&
                            call["to"].value("name", std::string{}) == "callee")
                        {
                            foundCallee = true;
                            break;
                        }
                    }
                }
                Check(foundCallee,
                    "outgoing call hierarchy identifies callee as caller's dependency");
            }
        }
        else
        {
            std::cerr << "[INFO] clangd startup detail: " << session.GetError() << '\n';
        }
    }
    else
    {
        std::cerr << "[INFO] clangd launch detail: " << session.GetError() << '\n';
        Check(false, "starts the discovered clangd process with a temporary compilation database");
    }

    session.Stop();
    std::filesystem::remove_all(fixtureRoot, error);
    return failures == 0 ? 0 : 1;
}
