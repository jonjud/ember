#pragma once
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

namespace ember {

enum class IncludeTraversalState { Idle, Running, Cancelling, Complete, Partial, Failed };

struct IncludeTraversalBudgets {
    std::size_t maxDocuments = 256;
    std::size_t maxEdges = 4096;
    std::chrono::seconds maxElapsed{30};
};

struct IncludeTraversalEdge {
    std::string includingUri;
    std::string targetUri;
    nlohmann::json range;
};

struct IncludeTraversalDocument {
    std::string uri;
    bool complete = false;
    std::size_t unresolvedLinks = 0;
    std::string error;
    nlohmann::json links = nlohmann::json::array();
};

struct IncludeTraversalPoll {
    enum class State { Pending, Complete, Failed };
    State state = State::Pending;
    nlohmann::json links = nlohmann::json::array();
    std::string error;
};

// Adapter boundary: the controller never owns or depends on a clangd process.
class IIncludeTraversalDocumentLinkSource {
public:
    virtual ~IIncludeTraversalDocumentLinkSource() = default;
    virtual bool BeginDocumentLinkRequest(const std::string& documentUri) = 0;
    virtual IncludeTraversalPoll PollDocumentLinkRequest() = 0;
    virtual void CancelDocumentLinkRequest() noexcept = 0;
};

class BoundedIncludeTraversalController {
public:
    using Clock = std::chrono::steady_clock;

    explicit BoundedIncludeTraversalController(IncludeTraversalBudgets budgets = {});
    [[nodiscard]] bool Start(const std::string& startDocumentUri,
        const std::filesystem::path& workspaceRoot, const std::string& compileContextId,
        const std::string& sessionId, Clock::time_point now = Clock::now());
    void Update(IIncludeTraversalDocumentLinkSource& source, const std::string& currentSessionId,
        Clock::time_point now = Clock::now());
    void Cancel(IIncludeTraversalDocumentLinkSource& source) noexcept;

    [[nodiscard]] IncludeTraversalState GetState() const noexcept { return m_state; }
    [[nodiscard]] const std::string& GetCompileContextId() const noexcept { return m_compileContextId; }
    [[nodiscard]] const std::string& GetSummaryReason() const noexcept { return m_summaryReason; }
    [[nodiscard]] const std::vector<IncludeTraversalEdge>& GetEdges() const noexcept { return m_edges; }
    [[nodiscard]] const std::vector<IncludeTraversalDocument>& GetDocuments() const noexcept { return m_documents; }
    [[nodiscard]] std::size_t GetVisitedCount() const noexcept { return m_documents.size(); }
    [[nodiscard]] std::size_t GetQueuedCount() const noexcept { return m_queue.size() - m_queueHead; }
    [[nodiscard]] std::size_t GetSkippedCount() const noexcept { return m_skippedCount; }
    [[nodiscard]] bool HasInFlightRequest() const noexcept { return m_inFlight; }

private:
    struct PendingDocument { std::string uri; std::string key; };
    [[nodiscard]] bool IsEligibleFileUri(const std::string& uri, std::string& normalizedKey) const;
    [[nodiscard]] bool ProcessLinks(const std::string& documentUri, const nlohmann::json& links);
    void Finish(IncludeTraversalState state, std::string reason);

    IncludeTraversalBudgets m_budgets;
    IncludeTraversalState m_state = IncludeTraversalState::Idle;
    std::filesystem::path m_workspaceRoot;
    std::string m_compileContextId, m_sessionId, m_summaryReason;
    Clock::time_point m_startedAt{};
    std::vector<PendingDocument> m_queue;
    std::size_t m_queueHead = 0;
    std::vector<IncludeTraversalEdge> m_edges;
    std::vector<IncludeTraversalDocument> m_documents;
    std::vector<std::string> m_visitedKeys;
    std::size_t m_skippedCount = 0;
    bool m_inFlight = false;
    bool m_hadPartial = false;
};

} // namespace ember
