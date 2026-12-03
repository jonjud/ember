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

std::string FileUriForTest(const std::filesystem::path& path)
{
    std::string value = std::filesystem::absolute(path).generic_string();
#ifdef _WIN32
    if (!value.empty() && value.front() != '/')
        value.insert(value.begin(), '/');
#endif
    constexpr char hex[] = "0123456789ABCDEF";
    std::string uri = "file://";
    for (const unsigned char ch : value)
    {
        const bool safe = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
            (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' ||
            ch == '~' || ch == '/' || ch == ':';
        if (safe)
            uri.push_back(static_cast<char>(ch));
        else
        {
            uri.push_back('%');
            uri.push_back(hex[ch >> 4U]);
            uri.push_back(hex[ch & 0x0FU]);
        }
    }
    return uri;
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
    const auto headerPath = fixtureRoot / "symbols.hpp";
    const auto databasePath = fixtureRoot / "compile_commands.json";
    {
        // call_hierarchy.cpp (0-based): 0 include, 1 int callee, 2 double callee,
        // 3 caller, 4 callerOverload, 5 declaredInHeader.
        std::ofstream header(headerPath, std::ios::binary);
        header << "int declaredInHeader(int value);\n";
        std::ofstream source(sourcePath, std::ios::binary);
        source << "#include \"symbols.hpp\"\n"
                  "int callee(int value) { return value; }\n"
                  "double callee(double value) { return value; }\n"
                  "int caller() { return callee(7); }\n"
                  "double callerOverload() { return callee(7.0); }\n"
                  "int declaredInHeader(int value) { return value; }\n"
                  "struct Animal { virtual ~Animal() = default; };\n"
                  "struct Dog : Animal {};\n"
                  "struct Cat : Animal {};\n";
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
        if (!header || !source || !database)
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
            Check(session.SupportsDefinition(),
                "real clangd advertises textDocument/definition capability");
            Check(session.SupportsTypeHierarchy(),
                "real clangd advertises type-hierarchy capability");

            const std::string headerUri = FileUriForTest(headerPath);
            const std::string sourceUri = FileUriForTest(sourcePath);
            const nlohmann::json declarationItem = {
                {"uri", headerUri},
                {"selectionRange", {{"start", {{"line", 0}, {"character", 4}}}}}
            };
            Check(session.OpenDocument(headerPath),
                "opens the declaration header through LSP textDocument/didOpen");
            // clangd resolves declaration-to-definition using the translation-unit index.
            // Let background indexing finish before asserting the cross-file result.
            (void)PumpUntil(session, [&] {
                return session.GetIndexingState() == ember::ClangdSession::IndexingState::Complete;
            }, std::chrono::seconds(7));
            Check(session.RequestDefinition(declarationItem),
                "requests the definition for a declaration in a separate header");
            const bool definitionReady = PumpUntil(session, [&] {
                return session.IsDefinitionComplete();
            }, std::chrono::seconds(7));
            if (definitionReady && session.GetDefinitions().empty())
                std::cerr << "[INFO] Definition result is empty; error: " << session.GetDefinitionError() << '\n';
            if (definitionReady)
                std::cerr << "[INFO] Expected definition URI: " << sourceUri << "\n[INFO] Actual definitions: " << session.GetDefinitions().dump() << '\n';
            bool foundDefinition = false;
            if (definitionReady)
            {
                for (const auto& location : session.GetDefinitions())
                {
                    if (!location.is_object())
                        continue;
                    const auto uri = location.contains("uri") ? location.value("uri", std::string{})
                        : location.value("targetUri", std::string{});
                    if (uri.ends_with("/call_hierarchy.cpp"))
                    {
                        foundDefinition = true;
                        break;
                    }
                }
            }
            Check(definitionReady && foundDefinition,
                "real clangd resolves the header declaration to its source definition");

            Check(session.RequestTypeHierarchy(sourceUri, 6, 7),
                "requests type hierarchy for the Animal base class");
            const bool animalPrepared = PumpUntil(session, [&] {
                return session.IsTypeHierarchyComplete();
            }, std::chrono::seconds(7));
            nlohmann::json animalItem;
            if (animalPrepared)
            {
                for (const auto& item : session.GetTypeHierarchyItems())
                    if (item.is_object() && item.value("name", std::string{}) == "Animal")
                    {
                        animalItem = item;
                        break;
                    }
            }
            Check(!animalItem.is_null(), "real clangd prepares the Animal TypeHierarchyItem");
            bool foundDog = false;
            bool foundCat = false;
            if (!animalItem.is_null())
            {
                Check(session.RequestSubtypes(animalItem), "requests direct subclasses of Animal");
                const bool subtypesReady = PumpUntil(session, [&] {
                    return session.AreSubtypesComplete();
                }, std::chrono::seconds(7));
                if (subtypesReady)
                {
                    for (const auto& item : session.GetSubtypes())
                    {
                        if (!item.is_object()) continue;
                        foundDog = foundDog || item.value("name", std::string{}) == "Dog";
                        foundCat = foundCat || item.value("name", std::string{}) == "Cat";
                    }
                }
                Check(subtypesReady && foundDog && foundCat,
                    "real clangd returns Dog and Cat as direct Animal subtypes");
            }

            Check(session.RequestTypeHierarchy(sourceUri, 7, 7),
                "requests type hierarchy for the Dog derived class");
            const bool dogPrepared = PumpUntil(session, [&] {
                return session.IsTypeHierarchyComplete();
            }, std::chrono::seconds(7));
            nlohmann::json dogItem;
            if (dogPrepared)
            {
                for (const auto& item : session.GetTypeHierarchyItems())
                    if (item.is_object() && item.value("name", std::string{}) == "Dog")
                    {
                        dogItem = item;
                        break;
                    }
            }
            Check(!dogItem.is_null(), "real clangd prepares the Dog TypeHierarchyItem");
            bool foundAnimalBase = false;
            if (!dogItem.is_null())
            {
                Check(session.RequestSupertypes(dogItem), "requests direct base classes of Dog");
                const bool supertypesReady = PumpUntil(session, [&] {
                    return session.AreSupertypesComplete();
                }, std::chrono::seconds(7));
                if (supertypesReady)
                    for (const auto& item : session.GetSupertypes())
                        if (item.is_object() && item.value("name", std::string{}) == "Animal")
                            foundAnimalBase = true;
                Check(supertypesReady && foundAnimalBase,
                    "real clangd returns Animal as Dog's direct supertype");
            }

            Check(session.RequestCallHierarchy(3, 5),
                "requests call hierarchy at the integer caller function in the overload fixture");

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
                Check(session.RequestCallHierarchy(1, 6),
                    "requests the integer callee declaration");
                const bool integerPrepared = PumpUntil(session, [&] {
                    return session.IsCallHierarchyComplete();
                }, std::chrono::seconds(7));
                nlohmann::json integerCalleeItem;
                if (integerPrepared)
                {
                    for (const auto& item : session.GetCallHierarchyItems())
                    {
                        if (item.is_object() &&
                            item.value("name", std::string{}) == "callee")
                        {
                            integerCalleeItem = item;
                            break;
                        }
                    }
                }
                Check(!integerCalleeItem.is_null(),
                    "prepares the integer overload as a concrete source symbol");

                bool foundIntegerCaller = false;
                if (!integerCalleeItem.is_null())
                {
                    Check(session.RequestIncomingCalls(integerCalleeItem),
                        "requests incoming calls for the integer overload");
                    const bool incomingReady = PumpUntil(session, [&] {
                        return session.AreIncomingCallsComplete();
                    }, std::chrono::seconds(7));
                    if (incomingReady)
                    {
                        for (const auto& call : session.GetIncomingCalls())
                        {
                            if (call.is_object() && call.contains("from") &&
                                call["from"].is_object() &&
                                call["from"].value("name", std::string{}) == "caller")
                            {
                                foundIntegerCaller = true;
                                break;
                            }
                        }
                    }
                    Check(incomingReady && foundIntegerCaller,
                        "incoming call hierarchy links the integer overload to caller");
                }

                Check(session.RequestCallHierarchy(2, 8),
                    "requests the floating-point callee declaration");
                const bool floatingPrepared = PumpUntil(session, [&] {
                    return session.IsCallHierarchyComplete();
                }, std::chrono::seconds(7));
                nlohmann::json floatingCalleeItem;
                if (floatingPrepared)
                {
                    for (const auto& item : session.GetCallHierarchyItems())
                    {
                        if (item.is_object() &&
                            item.value("name", std::string{}) == "callee")
                        {
                            floatingCalleeItem = item;
                            break;
                        }
                    }
                }
                Check(!floatingCalleeItem.is_null(),
                    "prepares the floating-point overload as a concrete source symbol");

                if (!floatingCalleeItem.is_null() && !integerCalleeItem.is_null())
                {
                    const bool distinctSymbols =
                        floatingCalleeItem.value("uri", std::string{}) ==
                            integerCalleeItem.value("uri", std::string{}) &&
                        floatingCalleeItem.value("selectionRange", nlohmann::json{}) !=
                            integerCalleeItem.value("selectionRange", nlohmann::json{});
                    Check(distinctSymbols,
                        "keeps floating-point and integer overloads at distinct source ranges");

                    Check(session.RequestIncomingCalls(floatingCalleeItem),
                        "requests incoming calls for the floating-point overload");
                    const bool floatingIncomingReady = PumpUntil(session, [&] {
                        return session.AreIncomingCallsComplete();
                    }, std::chrono::seconds(7));
                    bool foundFloatingCaller = false;
                    if (floatingIncomingReady)
                    {
                        for (const auto& call : session.GetIncomingCalls())
                        {
                            if (call.is_object() && call.contains("from") &&
                                call["from"].is_object() &&
                                call["from"].value("name", std::string{}) == "callerOverload")
                            {
                                foundFloatingCaller = true;
                                break;
                            }
                        }
                    }
                    Check(floatingIncomingReady && foundFloatingCaller,
                        "incoming call hierarchy links the floating-point overload to callerOverload");
                }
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
