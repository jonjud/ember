#include "Editor/BoundedIncludeTraversalController.hpp"

#include <algorithm>
#include <system_error>

namespace ember {
namespace {
bool DecodeFileUri(const std::string& uri, std::filesystem::path& path) {
    if (uri.rfind("file://", 0) != 0 || uri.size() <= 7 || uri.find_first_of("?#") != std::string::npos)
        return false;
    std::string encoded = uri.substr(7);
    if (encoded.rfind("localhost/", 0) == 0) encoded.erase(0, 9);
    else if (encoded.empty() || encoded.front() != '/') return false;

    std::string decoded;
    decoded.reserve(encoded.size());
    for (std::size_t i = 0; i < encoded.size(); ++i) {
        if (encoded[i] != '%') { decoded.push_back(encoded[i]); continue; }
        if (i + 2 >= encoded.size()) return false;
        const auto hex = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        const int high = hex(encoded[i + 1]), low = hex(encoded[i + 2]);
        if (high < 0 || low < 0) return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
        i += 2;
    }
#ifdef _WIN32
    if (decoded.size() >= 3 && decoded[0] == '/' &&
        ((decoded[1] >= 'A' && decoded[1] <= 'Z') || (decoded[1] >= 'a' && decoded[1] <= 'z')) &&
        decoded[2] == ':') decoded.erase(decoded.begin());
#endif
    const auto* utf8Data = reinterpret_cast<const char8_t*>(decoded.data());
    path = std::filesystem::path(std::u8string(utf8Data, decoded.size()));
    return path.is_absolute();
}

bool IsWithin(const std::filesystem::path& root, const std::filesystem::path& target) {
    auto relative = target.lexically_relative(root);
    if (relative.empty()) return target == root;
    const auto first = *relative.begin();
    return first != ".." && !relative.is_absolute();
}

bool ValidRange(const nlohmann::json& range) {
    if (!range.is_object() || !range.contains("start") || !range.contains("end")) return false;
    const auto validPosition = [](const nlohmann::json& p) {
        return p.is_object() && p.contains("line") && p["line"].is_number_integer() &&
            p.contains("character") && p["character"].is_number_integer() &&
            p["line"].get<long long>() >= 0 && p["character"].get<long long>() >= 0;
    };
    if (!validPosition(range["start"]) || !validPosition(range["end"])) return false;
    const auto& a = range["start"]; const auto& b = range["end"];
    return a["line"].get<long long>() < b["line"].get<long long>() ||
        (a["line"] == b["line"] && a["character"].get<long long>() <= b["character"].get<long long>());
}
}

BoundedIncludeTraversalController::BoundedIncludeTraversalController(IncludeTraversalBudgets budgets)
    : m_budgets(budgets) {
    if (m_budgets.maxDocuments == 0) m_budgets.maxDocuments = 1;
    if (m_budgets.maxEdges == 0) m_budgets.maxEdges = 1;
    if (m_budgets.maxElapsed <= std::chrono::seconds::zero())
        m_budgets.maxElapsed = std::chrono::seconds(1);
}

bool BoundedIncludeTraversalController::IsEligibleFileUri(
    const std::string& uri, std::string& normalizedKey) const {
    std::filesystem::path target;
    if (!DecodeFileUri(uri, target)) return false;
    std::error_code ec;
    target = std::filesystem::weakly_canonical(target, ec);
    if (ec || !IsWithin(m_workspaceRoot, target)) return false;
    normalizedKey = target.generic_string();
    return true;
}

bool BoundedIncludeTraversalController::Start(const std::string& startUri,
    const std::filesystem::path& workspaceRoot, const std::string& contextId,
    const std::string& sessionId, Clock::time_point now) {
    if (m_state == IncludeTraversalState::Running || contextId.empty() || sessionId.empty() ||
        !workspaceRoot.is_absolute()) return false;
    std::error_code ec;
    m_workspaceRoot = std::filesystem::weakly_canonical(workspaceRoot, ec);
    if (ec || m_workspaceRoot.empty()) return false;
    m_compileContextId = contextId;
    m_sessionId = sessionId;
    m_startedAt = now;
    m_queue.clear(); m_queueHead = 0; m_edges.clear(); m_documents.clear();
    m_visitedKeys.clear(); m_skippedCount = 0; m_inFlight = false; m_hadPartial = false; m_summaryReason.clear();
    std::string key;
    if (!IsEligibleFileUri(startUri, key)) {
        Finish(IncludeTraversalState::Failed, "The starting document must be a file inside the project workspace.");
        return false;
    }
    m_visitedKeys.push_back(key);
    m_queue.push_back({startUri, key});
    m_state = IncludeTraversalState::Running;
    return true;
}

bool BoundedIncludeTraversalController::ProcessLinks(
    const std::string& documentUri, const nlohmann::json& links) {
    if (!links.is_array()) return false;
    std::vector<IncludeTraversalEdge> parsed;
    std::vector<PendingDocument> discovered;
    std::vector<nlohmann::json> unresolvedLinks;
    std::size_t unresolved = 0, skipped = 0;
    for (const auto& link : links) {
        if (!link.is_object() || !link.contains("range") || !ValidRange(link["range"])) return false;
        const auto target = link.find("target");
        if (target == link.end()) {
            ++unresolved;
            unresolvedLinks.push_back(link);
            continue;
        }
        if (!target->is_string() || target->get<std::string>().empty()) { ++skipped; continue; }
        const std::string targetUri = target->get<std::string>();
        std::string key;
        if (!IsEligibleFileUri(targetUri, key)) { ++skipped; continue; }
        if (std::none_of(parsed.begin(), parsed.end(), [&](const IncludeTraversalEdge& edge) {
            return edge.targetUri == targetUri && edge.range == link["range"];
        })) parsed.push_back({documentUri, targetUri, link["range"]});
        if (std::find(m_visitedKeys.begin(), m_visitedKeys.end(), key) == m_visitedKeys.end() &&
            std::none_of(discovered.begin(), discovered.end(), [&](const PendingDocument& item) { return item.key == key; }))
            discovered.push_back({targetUri, key});
    }
    auto doc = std::find_if(m_documents.begin(), m_documents.end(),
        [&](const IncludeTraversalDocument& item) { return item.uri == documentUri; });
    const std::size_t remainingEdges = m_budgets.maxEdges > m_edges.size()
        ? m_budgets.maxEdges - m_edges.size() : 0;
    const bool exceededEdgeBudget = parsed.size() > remainingEdges;
    if (exceededEdgeBudget) {
        const std::size_t discardedEdges = parsed.size() - remainingEdges;
        parsed.resize(remainingEdges);
        m_skippedCount += skipped + discovered.size() + discardedEdges;
        m_edges.insert(m_edges.end(), parsed.begin(), parsed.end());
        m_hadPartial = true;
    } else {
        m_edges.insert(m_edges.end(), parsed.begin(), parsed.end());
        m_skippedCount += skipped;
    }

    // Only retain resolved links that passed workspace containment and the edge
    // budget. Keep unresolved links so the graph model can report their count.
    nlohmann::json retainedLinks = nlohmann::json::array();
    for (const auto& link : unresolvedLinks) retainedLinks.push_back(link);
    for (const auto& edge : parsed)
        retainedLinks.push_back({{"range", edge.range}, {"target", edge.targetUri}});
    if (doc != m_documents.end()) {
        doc->links = std::move(retainedLinks);
        doc->unresolvedLinks = unresolved;
        // Out-of-workspace links are intentionally excluded by policy. They
        // contribute to the skipped count, but do not make in-workspace
        // traversal coverage incomplete.
        doc->complete = !exceededEdgeBudget && unresolved == 0;
        if (!doc->complete) {
            doc->error = exceededEdgeBudget
                ? "The traversal edge budget was reached."
                : "Some links were unresolved.";
            m_hadPartial = true;
        }
    }
    if (exceededEdgeBudget) return false;

    for (auto& item : discovered) {
        if (m_visitedKeys.size() >= m_budgets.maxDocuments) {
            ++m_skippedCount;
            m_hadPartial = true;
            continue;
        }
        m_visitedKeys.push_back(item.key);
        m_queue.push_back(std::move(item));
    }
    return true;
}

void BoundedIncludeTraversalController::Finish(IncludeTraversalState state, std::string reason) {
    m_state = state;
    m_summaryReason = std::move(reason);
}

void BoundedIncludeTraversalController::Update(IIncludeTraversalDocumentLinkSource& source,
    const std::string& currentSessionId, Clock::time_point now) {
    if (m_state != IncludeTraversalState::Running) return;
    if (currentSessionId != m_sessionId) {
        if (m_inFlight) source.CancelDocumentLinkRequest();
        m_inFlight = false;
        Finish(IncludeTraversalState::Partial, "The clangd session changed during traversal.");
        return;
    }
    if (now - m_startedAt >= m_budgets.maxElapsed) {
        if (m_inFlight) source.CancelDocumentLinkRequest();
        m_inFlight = false;
        Finish(IncludeTraversalState::Partial, "The traversal time budget was reached.");
        return;
    }
    if (m_inFlight) {
        auto result = source.PollDocumentLinkRequest();
        if (result.state == IncludeTraversalPoll::State::Pending) return;
        m_inFlight = false;
        const std::string currentUri = m_documents.empty() ? std::string{} : m_documents.back().uri;
        if (result.state == IncludeTraversalPoll::State::Failed) {
            if (!m_documents.empty()) m_documents.back().error = result.error;
            m_hadPartial = true;
        } else if (!ProcessLinks(currentUri, result.links)) {
            Finish(IncludeTraversalState::Partial, "A document-link response was malformed or exceeded a resource budget.");
            return;
        }
    }
    if (m_queueHead >= m_queue.size()) {
        const bool complete = !m_hadPartial && std::all_of(m_documents.begin(), m_documents.end(),
            [](const IncludeTraversalDocument& doc) { return doc.complete; });
        Finish(complete ? IncludeTraversalState::Complete : IncludeTraversalState::Partial,
            complete ? "Reachable includes were queried within the declared policy and budgets." :
                "Traversal completed with partial coverage.");
        return;
    }
    if (m_documents.size() >= m_budgets.maxDocuments) {
        Finish(IncludeTraversalState::Partial, "The document budget was reached.");
        return;
    }
    const auto next = m_queue[m_queueHead++];
    m_documents.push_back({next.uri, false, 0, {}});
    if (!source.BeginDocumentLinkRequest(next.uri)) {
        m_documents.back().error = "Could not start the document-link request.";
        Finish(IncludeTraversalState::Partial, m_documents.back().error);
        return;
    }
    m_inFlight = true;
}

void BoundedIncludeTraversalController::Cancel(IIncludeTraversalDocumentLinkSource& source) noexcept {
    if (m_state != IncludeTraversalState::Running) return;
    if (m_inFlight) source.CancelDocumentLinkRequest();
    m_inFlight = false;
    Finish(IncludeTraversalState::Partial, "Traversal was cancelled by the user.");
}

} // namespace ember
