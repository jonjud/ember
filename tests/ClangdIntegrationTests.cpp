#include "Editor/BoundedIncludeTraversalController.hpp"
#include "Editor/ClangdDiscovery.hpp"
#include "Editor/ClangdSession.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <utility>
#include <unordered_map>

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

bool FilePathFromUriForTest(const std::string& uri, std::filesystem::path& path)
{
    if (uri.rfind("file://", 0) != 0)
        return false;

    std::string encoded = uri.substr(7);
    if (encoded.rfind("localhost/", 0) == 0)
        encoded.erase(0, 9);
    if (encoded.empty() || encoded.front() != '/')
        return false;

    std::string decoded;
    decoded.reserve(encoded.size());
    const auto hexValue = [](char value) -> int {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        return -1;
    };
    for (std::size_t index = 0; index < encoded.size(); ++index)
    {
        if (encoded[index] != '%')
        {
            decoded.push_back(encoded[index]);
            continue;
        }
        if (index + 2 >= encoded.size())
            return false;
        const int high = hexValue(encoded[index + 1]);
        const int low = hexValue(encoded[index + 2]);
        if (high < 0 || low < 0)
            return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
        index += 2;
    }

#ifdef _WIN32
    if (decoded.size() >= 3 && decoded[0] == '/' &&
        ((decoded[1] >= 'A' && decoded[1] <= 'Z') ||
         (decoded[1] >= 'a' && decoded[1] <= 'z')) && decoded[2] == ':')
        decoded.erase(decoded.begin());
#endif

    path = std::filesystem::path(decoded);
    return path.is_absolute();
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

class SessionDocumentLinkSource final : public ember::IIncludeTraversalDocumentLinkSource
{
public:
    SessionDocumentLinkSource(ember::ClangdSession& session,
        std::unordered_map<std::string, std::filesystem::path> documents)
        : m_session(session), m_documents(std::move(documents)) {}

    bool BeginDocumentLinkRequest(const std::string& documentUri) override
    {
        auto found = m_documents.find(documentUri);
        if (found != m_documents.end())
        {
            m_pending = m_session.RequestDocumentLinks(found->second);
            return m_pending;
        }

        // clangd may canonicalize a Windows short (8.3) path such as
        // RUNNER~1 to its long form (runneradmin). URI string equality is
        // therefore insufficient even though both paths identify the same file.
        std::filesystem::path requestedPath;
        if (!FilePathFromUriForTest(documentUri, requestedPath))
            return false;
        for (const auto& [knownUri, knownPath] : m_documents)
        {
            (void)knownUri;
            std::error_code error;
            if (std::filesystem::equivalent(requestedPath, knownPath, error) && !error)
            {
                m_pending = m_session.RequestDocumentLinks(knownPath);
                return m_pending;
            }
        }
        return false;
    }

    ember::IncludeTraversalPoll PollDocumentLinkRequest() override
    {
        if (!m_pending)
            return {ember::IncludeTraversalPoll::State::Failed, {},
                "No document-link request is pending."};
        if (!m_session.AreDocumentLinksComplete())
            return {};
        m_pending = false;
        if (!m_session.GetDocumentLinksError().empty())
            return {ember::IncludeTraversalPoll::State::Failed, {},
                m_session.GetDocumentLinksError()};
        return {ember::IncludeTraversalPoll::State::Complete,
            m_session.GetDocumentLinks(), {}};
    }

    void CancelDocumentLinkRequest() noexcept override
    {
        m_session.CancelDocumentLinksRequest();
        m_pending = false;
    }

private:
    ember::ClangdSession& m_session;
    std::unordered_map<std::string, std::filesystem::path> m_documents;
    bool m_pending = false;
};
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
    const auto includeSourcePath = fixtureRoot / "include_fixture.cpp";
    const auto headerPath = fixtureRoot / "symbols.hpp";
    const auto databasePath = fixtureRoot / "compile_commands.json";
    const auto nestedDirectory = fixtureRoot / "include" / "nested";
    const auto nestedHeaderPath = nestedDirectory / "first.hpp";
    const auto leafHeaderPath = nestedDirectory / "leaf.hpp";
    const auto enabledHeaderPath = fixtureRoot / "conditional_enabled.hpp";
    const auto disabledHeaderPath = fixtureRoot / "conditional_disabled.hpp";
    const auto variantADirectory = fixtureRoot / "variant-a";
    const auto variantBDirectory = fixtureRoot / "variant-b";
    const auto variantAHeaderPath = variantADirectory / "variant.hpp";
    const auto variantBHeaderPath = variantBDirectory / "variant.hpp";
    const auto variantASourcePath = fixtureRoot / "variant_a.cpp";
    const auto variantBSourcePath = fixtureRoot / "variant_b.cpp";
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
        std::ofstream includeSource(includeSourcePath, std::ios::binary);
        includeSource << "#include \"symbols.hpp\"\n"
                         "#include \"nested/first.hpp\"\n"
                         "#include <vector>\n"
                         "#if EMBER_FEATURE\n#include \"conditional_enabled.hpp\"\n"
                         "#else\n#include \"conditional_disabled.hpp\"\n#endif\n"
                         "int includeFixture() { return 0; }\n";
        std::filesystem::create_directories(nestedDirectory, error);
        std::filesystem::create_directories(variantADirectory, error);
        std::filesystem::create_directories(variantBDirectory, error);
        std::ofstream nestedHeader(nestedHeaderPath, std::ios::binary);
        nestedHeader << "#pragma once\n#include \"leaf.hpp\"\n";
        std::ofstream leafHeader(leafHeaderPath, std::ios::binary);
        leafHeader << "#pragma once\nstruct NestedLeaf {};\n";
        std::ofstream enabledHeader(enabledHeaderPath, std::ios::binary);
        enabledHeader << "#pragma once\nstruct EnabledFeature {};\n";
        std::ofstream disabledHeader(disabledHeaderPath, std::ios::binary);
        disabledHeader << "#pragma once\nstruct DisabledFeature {};\n";
        std::ofstream variantAHeader(variantAHeaderPath, std::ios::binary);
        variantAHeader << "#pragma once\nstruct VariantA {};\n";
        std::ofstream variantBHeader(variantBHeaderPath, std::ios::binary);
        variantBHeader << "#pragma once\nstruct VariantB {};\n";
        std::ofstream variantASource(variantASourcePath, std::ios::binary);
        variantASource << "#include \"variant.hpp\"\nVariantA makeA();\n";
        std::ofstream variantBSource(variantBSourcePath, std::ios::binary);
        variantBSource << "#include \"variant.hpp\"\nVariantB makeB();\n";
        std::ofstream database(databasePath, std::ios::binary);
        database << nlohmann::json::array({
            {
                {"directory", fixtureRoot.string()},
                {"file", sourcePath.string()},
                {"arguments", nlohmann::json::array({
                    "clang++", "-std=c++20", "-DEMBER_FEATURE=1", "-Iinclude", "-c", sourcePath.string(), "-o", "fixture.o"
                })}
            },
            {
                {"directory", fixtureRoot.string()},
                {"file", includeSourcePath.string()},
                {"arguments", nlohmann::json::array({
                    "clang++", "-std=c++20", "-DEMBER_FEATURE=1", "-Iinclude", "-c", includeSourcePath.string(), "-o", "include-fixture.o"
                })}
            },
            {
                {"directory", fixtureRoot.string()},
                {"file", variantASourcePath.string()},
                {"arguments", nlohmann::json::array({
                    "clang++", "-std=c++20", "-Ivariant-a", "-c", variantASourcePath.string(), "-o", "variant-a.o"
                })}
            },
            {
                {"directory", fixtureRoot.string()},
                {"file", variantBSourcePath.string()},
                {"arguments", nlohmann::json::array({
                    "clang++", "-std=c++20", "-Ivariant-b", "-c", variantBSourcePath.string(), "-o", "variant-b.o"
                })}
            }
        }).dump(2);
        if (!header || !source || !includeSource || !database || !nestedHeader || !leafHeader ||
            !enabledHeader || !disabledHeader || !variantAHeader || !variantBHeader ||
            !variantASource || !variantBSource)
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
            Check(session.SupportsDocumentLinks(),
                "real clangd advertises textDocument/documentLink capability");

            const std::string headerUri = FileUriForTest(headerPath);
            const std::string sourceUri = FileUriForTest(sourcePath);

            auto hasTarget = [](const nlohmann::json& links, const std::string& suffix) {
                for (const auto& link : links)
                    if (link.is_object() && link.contains("target") && link["target"].is_string() &&
                        link["target"].get<std::string>().ends_with(suffix))
                        return true;
                return false;
            };
            auto hasTargetContaining = [](const nlohmann::json& links, const std::string& part) {
                for (const auto& link : links)
                    if (link.is_object() && link.contains("target") && link["target"].is_string() &&
                        link["target"].get<std::string>().find(part) != std::string::npos)
                        return true;
                return false;
            };
            Check(session.RequestDocumentLinks(includeSourcePath),
                "requests resolved document links for the opened translation unit");
            const bool sourceLinksReady = PumpUntil(session, [&] {
                return session.AreDocumentLinksComplete();
            }, std::chrono::seconds(20));
            const std::string completedLinksUri = session.GetDocumentLinksUri();
            if (!sourceLinksReady || !completedLinksUri.ends_with("/include_fixture.cpp"))
                std::cerr << "[INFO] Document-link coverage URI: " << completedLinksUri
                          << " (complete=" << (sourceLinksReady ? "true" : "false") << ")\\n";
            Check(sourceLinksReady && completedLinksUri.ends_with("/include_fixture.cpp"),
                "records completed per-document coverage for the requested source URI");
            if (sourceLinksReady) {
                Check(hasTarget(session.GetDocumentLinks(), "/symbols.hpp") &&
                    hasTarget(session.GetDocumentLinks(), "/nested/first.hpp"),
                    "returns direct project-header targets from the source file");
                Check(hasTarget(session.GetDocumentLinks(), "/conditional_enabled.hpp") &&
                    !hasTarget(session.GetDocumentLinks(), "/conditional_disabled.hpp"),
                    "resolves the active conditional include using the translation-unit compile flags");
                Check(!hasTarget(session.GetDocumentLinks(), "/missing_include.hpp"),
                    "does not invent a target for an unresolved include");
                Check(hasTargetContaining(session.GetDocumentLinks(), "/vector"),
                    "returns a resolved system-header target when clangd provides one");
            }

            Check(session.RequestDocumentLinks(nestedHeaderPath),
                "opens a nested project header and requests its document links");
            const bool nestedLinksReady = PumpUntil(session, [&] {
                return session.AreDocumentLinksComplete();
            }, std::chrono::seconds(7));
            Check(nestedLinksReady && hasTarget(session.GetDocumentLinks(), "/leaf.hpp"),
                "returns the nested header-to-leaf direct include relationship");

            Check(session.RequestDocumentLinks(variantASourcePath),
                "requests document links using the first translation unit compile configuration");
            const bool variantALinksReady = PumpUntil(session, [&] {
                return session.AreDocumentLinksComplete();
            }, std::chrono::seconds(7));
            Check(variantALinksReady && hasTargetContaining(session.GetDocumentLinks(), "/variant-a/variant.hpp"),
                "resolves a shared include spelling through the first translation unit include path");
            Check(session.RequestDocumentLinks(variantBSourcePath),
                "requests document links using the second translation unit compile configuration");
            const bool variantBLinksReady = PumpUntil(session, [&] {
                return session.AreDocumentLinksComplete();
            }, std::chrono::seconds(7));
            Check(variantBLinksReady && hasTargetContaining(session.GetDocumentLinks(), "/variant-b/variant.hpp"),
                "resolves the same include spelling to a different target under another compile configuration");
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
            // Exercise the actual bounded BFS controller against the real clangd
            // document-link endpoint, rather than querying each nested file by hand.
            const std::string traversalSessionId = "real-clangd-include-fixture";
            SessionDocumentLinkSource traversalSource(session, {
                {FileUriForTest(includeSourcePath), includeSourcePath},
                {FileUriForTest(headerPath), headerPath},
                {FileUriForTest(nestedHeaderPath), nestedHeaderPath},
                {FileUriForTest(leafHeaderPath), leafHeaderPath},
                {FileUriForTest(enabledHeaderPath), enabledHeaderPath},
                {FileUriForTest(disabledHeaderPath), disabledHeaderPath}
            });
            ember::BoundedIncludeTraversalController traversal;
            Check(traversal.Start(FileUriForTest(includeSourcePath), fixtureRoot,
                "include-fixture-context", traversalSessionId),
                "starts bounded include traversal from a real clangd translation unit");
            const auto traversalDeadline = std::chrono::steady_clock::now() +
                std::chrono::seconds(20);
            while (traversal.GetState() == ember::IncludeTraversalState::Running &&
                std::chrono::steady_clock::now() < traversalDeadline)
            {
                if (!session.Pump())
                    break;
                traversal.Update(traversalSource, traversalSessionId);
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
            Check(traversal.GetState() == ember::IncludeTraversalState::Complete,
                "real clangd nested include traversal completes with honest in-workspace coverage");
            const auto& traversalEdges = traversal.GetEdges();
            const bool foundRootToNested = std::any_of(traversalEdges.begin(),
                traversalEdges.end(), [](const ember::IncludeTraversalEdge& edge) {
                    return edge.includingUri.ends_with("/include_fixture.cpp") &&
                        edge.targetUri.ends_with("/nested/first.hpp");
                });
            const bool foundNestedToLeaf = std::any_of(traversalEdges.begin(),
                traversalEdges.end(), [](const ember::IncludeTraversalEdge& edge) {
                    return edge.includingUri.ends_with("/nested/first.hpp") &&
                        edge.targetUri.ends_with("/leaf.hpp");
                });
            Check(foundRootToNested && foundNestedToLeaf,
                "real clangd BFS retains both translation-unit and nested-header include edges");
            Check(traversal.GetVisitedCount() >= 4,
                "real clangd BFS visits reachable project headers instead of stopping at direct includes");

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
