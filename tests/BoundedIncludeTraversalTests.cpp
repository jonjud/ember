#include "Editor/BoundedIncludeTraversalController.hpp"
#include <filesystem>
#include <iostream>

namespace {
std::string FileUri(const std::filesystem::path& path) {
    auto value = path.generic_string();
#ifdef _WIN32
    if (value.size() >= 2 && value[1] == ':') value.insert(value.begin(), '/');
#endif
    return "file://" + value;
}
int failures = 0;
void Check(bool value, const char* label) {
    if (value) std::cout << "[PASS] " << label << '\n';
    else { std::cerr << "[FAIL] " << label << '\n'; ++failures; }
}
nlohmann::json Range(int start, int end) {
    return {{"start", {{"line", 0}, {"character", start}}},
            {"end", {{"line", 0}, {"character", end}}}};
}
class FakeSource final : public ember::IIncludeTraversalDocumentLinkSource {
public:
    bool BeginDocumentLinkRequest(const std::string& uri) override {
        requested.push_back(uri); pending = true; return true;
    }
    ember::IncludeTraversalPoll PollDocumentLinkRequest() override {
        if (!pending) return {ember::IncludeTraversalPoll::State::Failed, {}, "no pending request"};
        pending = false;
        auto result = responses.front(); responses.erase(responses.begin()); return result;
    }
    void CancelDocumentLinkRequest() noexcept override { pending = false; cancelled = true; }
    std::vector<ember::IncludeTraversalPoll> responses;
    std::vector<std::string> requested;
    bool pending = false, cancelled = false;
};
}

int main() {
    const auto root = std::filesystem::temp_directory_path() / "ember-include-traversal-tests";
    std::error_code ec; std::filesystem::create_directories(root / "include", ec);
    const auto mainUri = FileUri(root / "main.cpp");
    const auto aUri = FileUri(root / "include/a.hpp");
    const auto bUri = FileUri(root / "include/b.hpp");
    const auto externalUri = FileUri(root.parent_path() / "outside.hpp");
    ember::BoundedIncludeTraversalController controller;
    FakeSource source;
    const auto start = ember::BoundedIncludeTraversalController::Clock::now();
    Check(controller.Start(mainUri, root, "ctx-a", "session-1", start), "starts from a file inside workspace");
    source.responses = {
        {ember::IncludeTraversalPoll::State::Complete,
            nlohmann::json::array({{{"range", Range(1, 4)}, {"target", aUri}},
                                   {{"range", Range(1, 4)}, {"target", aUri}},
                                   {{"range", Range(5, 8)}, {"target", bUri}},
                                   {{"range", Range(9, 12)}, {"target", externalUri}}}), {}},
        {ember::IncludeTraversalPoll::State::Complete,
            nlohmann::json::array({{{"range", Range(1, 4)}, {"target", mainUri}}}), {}},
        {ember::IncludeTraversalPoll::State::Complete, nlohmann::json::array(), {}}
    };
    for (int i = 0; i < 12 && controller.GetState() == ember::IncludeTraversalState::Running; ++i)
        controller.Update(source, "session-1", start + std::chrono::milliseconds(i));
    Check(controller.GetState() == ember::IncludeTraversalState::Complete, "completes a bounded breadth-first traversal");
    Check(source.requested.size() == 3 && source.requested[0] == mainUri &&
        source.requested[1] == aUri && source.requested[2] == bUri, "queries documents in breadth-first order");
    Check(controller.GetEdges().size() == 3, "retains direct edges and terminates a cycle");
    Check(controller.GetDocuments().size() == 3 &&
        controller.GetDocuments().front().links.size() == 2,
        "retains only workspace-contained link evidence for graph model integration");
    Check(controller.GetSkippedCount() == 1,
        "excludes links that resolve outside the workspace");
    Check(controller.GetCompileContextId() == "ctx-a", "retains the opaque compile context");

    ember::BoundedIncludeTraversalController cancelled;
    FakeSource cancelSource;
    Check(cancelled.Start(mainUri, root, "ctx-a", "session-1", start), "starts a second traversal");
    cancelled.Update(cancelSource, "session-1", start);
    cancelled.Cancel(cancelSource);
    Check(cancelled.GetState() == ember::IncludeTraversalState::Partial && cancelSource.cancelled,
        "cancels an in-flight request and reports partial coverage");

    ember::BoundedIncludeTraversalController stale;
    FakeSource staleSource;
    Check(stale.Start(mainUri, root, "ctx-a", "session-1", start), "starts a session-bound traversal");
    stale.Update(staleSource, "session-1", start);
    Check(stale.HasInFlightRequest(), "starts a document-link request before session replacement");
    stale.Update(staleSource, "session-2", start);
    Check(stale.GetState() == ember::IncludeTraversalState::Partial && staleSource.cancelled,
        "rejects a replaced clangd session");

    std::filesystem::remove_all(root, ec);
    return failures == 0 ? 0 : 1;
}
