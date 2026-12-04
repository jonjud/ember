#include "Editor/EditorCodeRelationshipGraphPanel.hpp"
#include "Editor/BoundedIncludeTraversalController.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <SDL3/SDL.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <map>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ember
{
namespace
{
int ResizeStringInputCallback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
    {
        auto* value = static_cast<std::string*>(data->UserData);
        value->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value->data();
    }
    return 0;
}

void InputTextWithHint(const char* label, const char* hint, std::string& value)
{
    ImGui::InputTextWithHint(label, hint, value.data(), value.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeStringInputCallback, &value);
}

bool DecodeFileUriPath(const std::string& uri, std::filesystem::path& path)
{
    if (uri.rfind("file://", 0) != 0 || uri.size() <= 7 ||
        uri.find_first_of("?#") != std::string::npos) return false;
    std::string encoded = uri.substr(7);
    if (encoded.rfind("localhost/", 0) == 0) encoded.erase(0, 9);
    if (encoded.empty() || encoded.front() != '/') return false;
    std::string decoded;
    decoded.reserve(encoded.size());
    const auto hex = [](char c) -> int
    {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < encoded.size(); ++i)
    {
        if (encoded[i] != '%') { decoded.push_back(encoded[i]); continue; }
        if (i + 2 >= encoded.size()) return false;
        const int high = hex(encoded[i + 1]), low = hex(encoded[i + 2]);
        if (high < 0 || low < 0) return false;
        decoded.push_back(static_cast<char>((high << 4) | low));
        i += 2;
    }
#ifdef _WIN32
    if (decoded.size() >= 3 && decoded[0] == '/' &&
        ((decoded[1] >= 'A' && decoded[1] <= 'Z') ||
         (decoded[1] >= 'a' && decoded[1] <= 'z')) && decoded[2] == ':')
        decoded.erase(decoded.begin());
#endif
    const auto* data = reinterpret_cast<const char8_t*>(decoded.data());
    path = std::filesystem::path(std::u8string(data, decoded.size()));
    return path.is_absolute();
}

class ClangdIncludeTraversalSource final : public IIncludeTraversalDocumentLinkSource
{
public:
    explicit ClangdIncludeTraversalSource(ClangdSession& session) : m_session(session) {}
    bool BeginDocumentLinkRequest(const std::string& documentUri) override
    {
        std::filesystem::path path;
        return DecodeFileUriPath(documentUri, path) && m_session.RequestDocumentLinks(path);
    }
    IncludeTraversalPoll PollDocumentLinkRequest() override
    {
        if (m_session.GetState() != ClangdSession::State::Ready &&
            !m_session.AreDocumentLinksComplete())
            return {IncludeTraversalPoll::State::Failed, {}, "The clangd session stopped during traversal."};
        if (!m_session.AreDocumentLinksComplete()) return {};
        IncludeTraversalPoll result;
        result.state = m_session.GetDocumentLinksError().empty()
            ? IncludeTraversalPoll::State::Complete : IncludeTraversalPoll::State::Failed;
        result.links = m_session.GetDocumentLinks();
        result.error = m_session.GetDocumentLinksError();
        return result;
    }
    void CancelDocumentLinkRequest() noexcept override
    {
        m_session.CancelDocumentLinksRequest();
    }
private:
    ClangdSession& m_session;
};
} // namespace

void EditorCodeRelationshipGraphPanel::Draw(
    bool& showGraph, ClangdSession* clangdSession,
    int& queryLine, int& queryCharacter, int& selectedSymbol,
    bool& awaitingCalls, bool& incomingPending, bool& outgoingPending, bool& definitionPending,
    bool& typeHierarchyPending, bool& supertypesPending, bool& subtypesPending,
    bool& documentLinksPending, const std::string& includeContextId,
    BoundedIncludeTraversalController& includeTraversal, bool& includeTraversalApplied,
    const std::filesystem::path& workspaceRoot, const std::string& sessionId,
    bool& requestHadFailure, std::string& selectedNodeId, std::string& selectedDefinitionId,
    std::string& typeHierarchySymbolId, nlohmann::json& typeHierarchySourceItem,
    nlohmann::json& typeHierarchyPreparedItem,
    std::string& symbolFilter,
    std::unordered_set<std::string>& collapsedNodes, float& zoom, float& panX, float& panY,
    std::string& status, nlohmann::json& preparedItem, CodeGraphDataModel& codeGraph)
{
    if (clangdSession && includeTraversal.GetState() == IncludeTraversalState::Running)
    {
        ClangdIncludeTraversalSource source(*clangdSession);
        includeTraversal.Update(source, sessionId);
    }
    if (!showGraph) return;
    if (ImGui::Begin("Code Relationship Graph", &showGraph))
    {
        if (!clangdSession || clangdSession->GetState() != ClangdSession::State::Ready)
        {
            ImGui::TextDisabled("Start clangd in Project Settings and wait until it is ready.");
        }
        else if (!clangdSession->SupportsCallHierarchy() && !clangdSession->SupportsTypeHierarchy() &&
            !clangdSession->SupportsDocumentLinks())
        {
            ImGui::TextDisabled("The configured language server does not support call hierarchy, type hierarchy or document links.");
        }
        else
        {
            ImGui::TextWrapped("Query compiler-aware calls, inheritance and direct include relationships. Results are bounded to the requested symbols and translation units, not a complete project-wide graph.");
            ImGui::SetNextItemWidth(110.0F);
            ImGui::InputInt("Line (0-based)", &queryLine);
            ImGui::SameLine();
            ImGui::SetNextItemWidth(110.0F);
            ImGui::InputInt("Character", &queryCharacter);
            ImGui::SameLine();
            ImGui::BeginDisabled(queryLine < 0 || queryCharacter < 0 ||
                awaitingCalls || !clangdSession->SupportsCallHierarchy() ||
                !clangdSession->IsCallHierarchyComplete() && status == "Preparing symbol candidates...");
            if (ImGui::Button("Find Symbol"))
            {
                codeGraph.Clear();
                preparedItem = nlohmann::json();
                selectedSymbol = 0;
                selectedNodeId.clear();
                selectedDefinitionId.clear();
                definitionPending = false;
                typeHierarchyPending = false;
                supertypesPending = false;
                subtypesPending = false;
                typeHierarchySymbolId.clear();
                typeHierarchySourceItem = nlohmann::json();
                typeHierarchyPreparedItem = nlohmann::json();
                collapsedNodes.clear();
                symbolFilter.clear();
                awaitingCalls = false;
                if (clangdSession->RequestCallHierarchy(queryLine, queryCharacter))
                    status = "Preparing symbol candidates...";
                else
                    status = clangdSession->GetCallHierarchyError();
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(queryLine < 0 || queryCharacter < 0 || awaitingCalls ||
                !clangdSession->SupportsTypeHierarchy());
            if (ImGui::Button("Find Type"))
            {
                typeHierarchySourceItem = nlohmann::json();
                typeHierarchyPreparedItem = nlohmann::json();
                typeHierarchySymbolId.clear();
                typeHierarchyPending = clangdSession->RequestTypeHierarchy(queryLine, queryCharacter);
                supertypesPending = false;
                subtypesPending = false;
                requestHadFailure = !typeHierarchyPending;
                awaitingCalls = typeHierarchyPending;
                status = typeHierarchyPending ? "Preparing type hierarchy..." : clangdSession->GetTypeHierarchyError();
            }
            ImGui::EndDisabled();

            if (status == "Preparing symbol candidates..." &&
                clangdSession->IsCallHierarchyComplete())
            {
                const auto& items = clangdSession->GetCallHierarchyItems();
                status = items.empty() ? "No symbol found at that source position."
                    : "Found " + std::to_string(items.size()) + " symbol candidate(s). Select one and load its calls.";
            }

            const auto requestNodeCalls = [&](const nlohmann::json& item)
            {
                preparedItem = item;
                incomingPending = clangdSession->RequestIncomingCalls(item);
                outgoingPending = clangdSession->RequestOutgoingCalls(item);
                definitionPending = clangdSession->RequestDefinition(item);
                selectedDefinitionId.clear();
                requestHadFailure = !incomingPending || !outgoingPending || !definitionPending;
                if (!incomingPending)
                    (void)codeGraph.AddIncomingCalls(item, nlohmann::json::array(), CodeGraphCoverage::Partial);
                if (!outgoingPending)
                    (void)codeGraph.AddOutgoingCalls(item, nlohmann::json::array(), CodeGraphCoverage::Partial);
                if (!definitionPending)
                    (void)codeGraph.AddDefinitionLocations(item, nlohmann::json::array(), CodeGraphCoverage::Partial);
                awaitingCalls = incomingPending || outgoingPending || definitionPending;
                status = awaitingCalls ? "Loading graph relationships..." :
                    clangdSession->GetCallHierarchyError();
            };

            const auto& items = clangdSession->GetCallHierarchyItems();
            if (clangdSession->IsCallHierarchyComplete() && !items.empty())
            {
                ImGui::SeparatorText("Symbol Candidates");
                for (std::size_t i = 0; i < items.size(); ++i)
                {
                    const std::string label = items[i].value("name", std::string("<unnamed>")) +
                        "  [" + items[i].value("uri", std::string{}) + "]";
                    ImGui::PushID(static_cast<int>(i));
                    if (ImGui::Selectable(label.c_str(), selectedSymbol == static_cast<int>(i)))
                        selectedSymbol = static_cast<int>(i);
                    ImGui::PopID();
                }
                ImGui::BeginDisabled(awaitingCalls || !clangdSession->SupportsCallHierarchy() || selectedSymbol < 0 ||
                    selectedSymbol >= static_cast<int>(items.size()));
                if (ImGui::Button("Load Incoming + Outgoing Calls"))
                {
                    preparedItem = items[static_cast<std::size_t>(selectedSymbol)];
                    std::string nodeId;
                    (void)codeGraph.AddSymbol(preparedItem, &nodeId);
                    selectedNodeId = nodeId;
                    requestNodeCalls(preparedItem);
                }
                ImGui::EndDisabled();
            }

            if (incomingPending && clangdSession->AreIncomingCallsComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetIncomingCallsError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddIncomingCalls(
                    preparedItem, clangdSession->GetIncomingCalls(), coverage))
                    requestHadFailure = true;
                incomingPending = false;
            }
            if (outgoingPending && clangdSession->AreOutgoingCallsComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetOutgoingCallsError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddOutgoingCalls(
                    preparedItem, clangdSession->GetOutgoingCalls(), coverage))
                    requestHadFailure = true;
                outgoingPending = false;
            }
            if (definitionPending && clangdSession->IsDefinitionComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetDefinitionError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddDefinitionLocations(
                    preparedItem, clangdSession->GetDefinitions(), coverage))
                    requestHadFailure = true;
                definitionPending = false;
            }
            if (typeHierarchyPending && clangdSession->IsTypeHierarchyComplete())
            {
                typeHierarchyPending = false;
                const auto& typeItems = clangdSession->GetTypeHierarchyItems();
                if (!clangdSession->GetTypeHierarchyError().empty() || typeItems.empty())
                {
                    const CodeGraphCoverage coverage = clangdSession->GetTypeHierarchyError().empty()
                        ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                    if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                    if (typeHierarchySourceItem.is_object())
                    {
                        (void)codeGraph.AddSupertypes(typeHierarchySourceItem, nlohmann::json::array(), coverage);
                        (void)codeGraph.AddSubtypes(typeHierarchySourceItem, nlohmann::json::array(), coverage);
                    }
                    status = !clangdSession->GetTypeHierarchyError().empty()
                        ? clangdSession->GetTypeHierarchyError()
                        : "No type symbol found at that source position.";
                }
                else
                {
                    const nlohmann::json* selectedType = &typeItems.front();
                    if (typeHierarchySourceItem.is_object())
                    {
                        const auto expectedName = typeHierarchySourceItem.value("name", std::string{});
                        const auto expectedUri = typeHierarchySourceItem.value("uri", std::string{});
                        const auto match = std::find_if(typeItems.begin(), typeItems.end(), [&](const nlohmann::json& item)
                        {
                            return item.is_object() && item.value("name", std::string{}) == expectedName &&
                                item.value("uri", std::string{}) == expectedUri;
                        });
                        if (match != typeItems.end()) selectedType = &*match;
                    }
                    typeHierarchyPreparedItem = *selectedType;
                    if (!codeGraph.AddSymbol(typeHierarchyPreparedItem, &typeHierarchySymbolId,
                        CodeGraphProvenance::ClangdTypeHierarchy))
                    {
                        requestHadFailure = true;
                        status = codeGraph.GetError();
                    }
                    else
                    {
                        selectedNodeId = typeHierarchySymbolId;
                        supertypesPending = clangdSession->RequestSupertypes(typeHierarchyPreparedItem);
                        subtypesPending = clangdSession->RequestSubtypes(typeHierarchyPreparedItem);
                        if (!supertypesPending)
                        {
                            requestHadFailure = true;
                            (void)codeGraph.AddSupertypes(typeHierarchyPreparedItem, nlohmann::json::array(), CodeGraphCoverage::Partial);
                        }
                        if (!subtypesPending)
                        {
                            requestHadFailure = true;
                            (void)codeGraph.AddSubtypes(typeHierarchyPreparedItem, nlohmann::json::array(), CodeGraphCoverage::Partial);
                        }
                        status = "Loading direct base and derived classes...";
                    }
                }
            }
            if (supertypesPending && clangdSession->AreSupertypesComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetSupertypesError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddSupertypes(typeHierarchyPreparedItem, clangdSession->GetSupertypes(), coverage))
                    requestHadFailure = true;
                supertypesPending = false;
            }
            if (subtypesPending && clangdSession->AreSubtypesComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetSubtypesError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddSubtypes(typeHierarchyPreparedItem, clangdSession->GetSubtypes(), coverage))
                    requestHadFailure = true;
                subtypesPending = false;
            }
            if (documentLinksPending && clangdSession->AreDocumentLinksComplete())
            {
                const CodeGraphCoverage coverage = clangdSession->GetDocumentLinksError().empty()
                    ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                if (coverage == CodeGraphCoverage::Partial) requestHadFailure = true;
                if (!codeGraph.AddDocumentLinks(
                    clangdSession->GetDocumentLinksUri(), includeContextId,
                    clangdSession->GetDocumentLinks(), coverage))
                    requestHadFailure = true;
                documentLinksPending = false;
            }
            if (awaitingCalls && !incomingPending && !outgoingPending && !definitionPending &&
                !typeHierarchyPending && !supertypesPending && !subtypesPending)
            {
                awaitingCalls = false;
                if (status != "No type symbol found at that source position.")
                    status = requestHadFailure
                        ? "Graph updated with partial semantic-query coverage. Check the clangd response and coverage indicators."
                        : "Graph relationships loaded. Empty results are limited to the selected symbol query.";
            }

            if (!status.empty()) ImGui::TextWrapped("%s", status.c_str());

            ImGui::SeparatorText("Include Relationships");
            const auto& translationUnit = clangdSession->GetTranslationUnit();
            const bool traversalRunning = includeTraversal.GetState() == IncludeTraversalState::Running;
            ImGui::TextDisabled("Bounded project traversal: workspace-only, sequential clangd requests; maximum 256 documents, 4096 links, 30 seconds.");
            ImGui::BeginDisabled(traversalRunning || documentLinksPending || translationUnit.empty() ||
                workspaceRoot.empty() || includeContextId.empty() || !clangdSession->SupportsDocumentLinks());
            if (ImGui::Button("Traverse Project Includes"))
            {
                const bool started = includeTraversal.Start(
                    clangdSession->GetDocumentUri(),
                    workspaceRoot, includeContextId, sessionId);
                includeTraversalApplied = !started;
                if (!started)
                    status = includeTraversal.GetSummaryReason().empty()
                        ? "Could not start project include traversal." : includeTraversal.GetSummaryReason();
                else
                    status = "Traversing reachable project includes...";
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(!traversalRunning);
            if (ImGui::Button("Cancel Traversal"))
            {
                ClangdIncludeTraversalSource source(*clangdSession);
                includeTraversal.Cancel(source);
                includeTraversalApplied = false;
            }
            ImGui::EndDisabled();
            const auto traversalStateText = [&]()
            {
                switch (includeTraversal.GetState())
                {
                case IncludeTraversalState::Running: return "running";
                case IncludeTraversalState::Cancelling: return "cancelling";
                case IncludeTraversalState::Complete: return "complete";
                case IncludeTraversalState::Partial: return "partial";
                case IncludeTraversalState::Failed: return "failed";
                default: return "idle";
                }
            };
            if (includeTraversal.GetState() != IncludeTraversalState::Idle)
            {
                ImGui::TextDisabled("Traversal: %s | documents: %zu | queued: %zu | links: %zu | skipped: %zu",
                    traversalStateText(), includeTraversal.GetVisitedCount(), includeTraversal.GetQueuedCount(),
                    includeTraversal.GetEdges().size(), includeTraversal.GetSkippedCount());
                if (!includeTraversal.GetSummaryReason().empty())
                    ImGui::TextWrapped("%s", includeTraversal.GetSummaryReason().c_str());
            }
            if (includeTraversal.GetState() == IncludeTraversalState::Complete ||
                includeTraversal.GetState() == IncludeTraversalState::Partial ||
                includeTraversal.GetState() == IncludeTraversalState::Failed)
            {
                if (!includeTraversalApplied)
                {
                    for (const auto& document : includeTraversal.GetDocuments())
                    {
                        const auto coverage = document.complete && includeTraversal.GetState() == IncludeTraversalState::Complete
                            ? CodeGraphCoverage::Complete : CodeGraphCoverage::Partial;
                        if (!codeGraph.AddDocumentLinks(document.uri, includeContextId, document.links, coverage))
                            requestHadFailure = true;
                    }
                    includeTraversalApplied = true;
                }
            }
            ImGui::TextWrapped("Active translation unit: %s", translationUnit.string().c_str());
            ImGui::TextDisabled("Compile context is scoped to the configured compilation database and this translation unit.");
            ImGui::BeginDisabled(!clangdSession->SupportsDocumentLinks() || documentLinksPending || traversalRunning ||
                translationUnit.empty() || includeContextId.empty());
            if (ImGui::Button("Query Includes for Active Translation Unit"))
            {
                documentLinksPending = clangdSession->RequestDocumentLinks(translationUnit);
                if (!documentLinksPending)
                    status = clangdSession->GetDocumentLinksError();
                else
                    status = "Querying direct include relationships...";
            }
            ImGui::EndDisabled();
            if (documentLinksPending)
                ImGui::TextDisabled("Loading direct include relationships...");
            if (!clangdSession->SupportsDocumentLinks())
                ImGui::TextDisabled("The configured language server does not support document links.");
            if (!clangdSession->GetDocumentLinksError().empty())
                ImGui::TextWrapped("Include query: %s", clangdSession->GetDocumentLinksError().c_str());

            const std::string includeDocumentUri = clangdSession->GetDocumentUri();
            const CodeGraphCoverage includeCoverage = includeDocumentUri.empty()
                ? CodeGraphCoverage::Unqueried
                : codeGraph.GetIncludeCoverage(includeDocumentUri, includeContextId);
            const std::size_t unresolvedIncludes = includeDocumentUri.empty()
                ? 0 : codeGraph.GetUnresolvedIncludeCount(includeDocumentUri, includeContextId);
            const char* includeCoverageText =
                includeCoverage == CodeGraphCoverage::Complete ? "complete" :
                includeCoverage == CodeGraphCoverage::Partial ? "partial" : "unqueried";
            ImGui::TextDisabled("Include coverage: %s | unresolved links: %zu",
                includeCoverageText, unresolvedIncludes);
            std::size_t visibleIncludeCount = 0;
            for (const auto& [edgeId, edge] : codeGraph.GetIncludeEdges())
            {
                (void)edgeId;
                if (edge.includingFileUri != includeDocumentUri ||
                    edge.compileContextId != includeContextId) continue;
                ++visibleIncludeCount;
                const std::string label = edge.targetFileUri + "  (line " +
                    std::to_string(edge.linkRange.start.line + 1) + ")";
                if (ImGui::Selectable(label.c_str()))
                    (void)SDL_OpenURL(edge.targetFileUri.c_str());
            }
            if (visibleIncludeCount == 0 && includeCoverage == CodeGraphCoverage::Unqueried)
                ImGui::TextDisabled("Include relationships have not been queried yet.");
            else if (visibleIncludeCount == 0)
                ImGui::TextDisabled("No resolved include targets were returned for this context.");

            if (!includeTraversal.GetDocuments().empty())
            {
                ImGui::SeparatorText("Project Include Traversal Results");
                for (const auto& [edgeId, edge] : codeGraph.GetIncludeEdges())
                {
                    (void)edgeId;
                    if (edge.compileContextId != includeContextId ||
                        edge.includingFileUri == includeDocumentUri) continue;
                    const std::string label = edge.includingFileUri + " -> " +
                        edge.targetFileUri + "  (line " +
                        std::to_string(edge.linkRange.start.line + 1) + ")";
                    if (ImGui::Selectable(label.c_str()))
                        (void)SDL_OpenURL(edge.targetFileUri.c_str());
                }
            }

            ImGui::SeparatorText("Graph Canvas");
            ImGui::SetNextItemWidth(240.0F);
            InputTextWithHint("##GraphSymbolFilter", "Filter symbols by name...", symbolFilter);
            ImGui::SameLine();
            if (ImGui::Button("Clear Filter")) symbolFilter[0] = 0;
            ImGui::SameLine();
            if (ImGui::Button("Expand All")) collapsedNodes.clear();
            const auto matchesGraphFilter = [&](const CodeGraphNode& node)
            {
                if (symbolFilter.empty()) return true;
                std::string name = node.name;
                std::string filter = symbolFilter;
                std::transform(name.begin(), name.end(), name.begin(),
                    [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                std::transform(filter.begin(), filter.end(), filter.begin(),
                    [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                return name.find(filter) != std::string::npos;
            };
            std::unordered_set<std::string> visibleNodeIds;
            for (const auto& [id, node] : codeGraph.GetNodes())
                if (matchesGraphFilter(node)) visibleNodeIds.insert(id);
            ImGui::SameLine();
            ImGui::TextDisabled("%zu / %zu symbols", visibleNodeIds.size(), codeGraph.GetNodes().size());
            if (codeGraph.GetNodes().empty())
            {
                ImGui::TextDisabled("Find a symbol or type to display compiler-aware relationships.");
            }
            else
            {
                if (ImGui::Button("Zoom -"))
                    zoom = std::max(0.35F, zoom / 1.2F);
                ImGui::SameLine();
                if (ImGui::Button("Zoom +"))
                    zoom = std::min(2.5F, zoom * 1.2F);
                ImGui::SameLine();
                if (ImGui::Button("Reset View"))
                {
                    zoom = 1.0F;
                    panX = 0.0F;
                    panY = 0.0F;
                }
                ImGui::SameLine();
                ImGui::TextDisabled("Zoom: %.0f%%", zoom * 100.0F);

                ImGui::BeginChild("CodeRelationshipGraphCanvas", ImVec2(0.0F, 320.0F), true);
                const ImVec2 canvasOrigin = ImGui::GetCursorScreenPos();
                const ImVec2 canvasSize = ImGui::GetContentRegionAvail();
                ImDrawList* drawList = ImGui::GetWindowDrawList();
                const ImVec2 canvasEnd(canvasOrigin.x + canvasSize.x, canvasOrigin.y + canvasSize.y);
                drawList->AddRectFilled(canvasOrigin, canvasEnd, IM_COL32(24, 28, 36, 255), 5.0F);
                const ImVec2 canvasCenter(canvasOrigin.x + canvasSize.x * 0.5F,
                    canvasOrigin.y + canvasSize.y * 0.5F);

                // Zoom around the mouse position so the point under the cursor stays fixed.
                if (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0.0F)
                {
                    const float oldZoom = zoom;
                    const float newZoom = std::clamp(oldZoom * std::pow(1.15F, ImGui::GetIO().MouseWheel),
                        0.35F, 2.5F);
                    const ImVec2 mouse = ImGui::GetIO().MousePos;
                    const float ratio = newZoom / oldZoom;
                    panX = mouse.x - canvasCenter.x -
                        (mouse.x - canvasCenter.x - panX) * ratio;
                    panY = mouse.y - canvasCenter.y -
                        (mouse.y - canvasCenter.y - panY) * ratio;
                    zoom = newZoom;
                }
                if (ImGui::IsWindowHovered() && ImGui::IsMouseDragging(ImGuiMouseButton_Middle))
                {
                    const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Middle);
                    panX += drag.x;
                    panY += drag.y;
                    ImGui::ResetMouseDragDelta(ImGuiMouseButton_Middle);
                }

                const float nodeWidth = 176.0F * zoom;
                const float nodeHeight = 48.0F * zoom;
                const float centerX = canvasCenter.x + panX;
                const float centerY = canvasCenter.y + panY;
                const float columnOffset = std::max(105.0F, std::min(230.0F, canvasSize.x * 0.31F)) * zoom;
                std::map<std::string, ImVec2> nodeCenters;
                std::map<std::string, std::vector<std::pair<std::string, int>>> adjacency;
                for (const auto& [edgeId, edge] : codeGraph.GetEdges())
                {
                    (void)edgeId;
                    if (!visibleNodeIds.contains(edge.from) || !visibleNodeIds.contains(edge.to)) continue;
                    adjacency[edge.from].emplace_back(edge.to, 1);
                    adjacency[edge.to].emplace_back(edge.from, -1);
                }

                // Assign each connected node a depth and the side of the first edge
                // from the selected symbol, so expanded layers remain readable.
                std::map<std::string, int> nodeDepth;
                std::map<std::string, int> nodeSide;
                std::vector<std::string> traversal;
                if (codeGraph.GetNodes().contains(selectedNodeId))
                {
                    nodeDepth[selectedNodeId] = 0;
                    nodeSide[selectedNodeId] = 0;
                    traversal.push_back(selectedNodeId);
                    for (std::size_t cursor = 0; cursor < traversal.size(); ++cursor)
                    {
                        const std::string current = traversal[cursor];
                        if (collapsedNodes.contains(current)) continue;
                        const auto neighbors = adjacency.find(current);
                        if (neighbors == adjacency.end()) continue;
                        for (const auto& [neighbor, direction] : neighbors->second)
                        {
                            if (nodeDepth.contains(neighbor)) continue;
                            nodeDepth[neighbor] = nodeDepth[current] + 1;
                            nodeSide[neighbor] = nodeDepth[current] == 0
                                ? direction : nodeSide[current];
                            traversal.push_back(neighbor);
                        }
                    }
                }
                if (!collapsedNodes.empty())
                {
                    for (auto it = visibleNodeIds.begin(); it != visibleNodeIds.end();)
                    {
                        if (!nodeDepth.contains(*it)) it = visibleNodeIds.erase(it);
                        else ++it;
                    }
                }
                if (nodeDepth.contains(selectedNodeId))
                    nodeCenters[selectedNodeId] = ImVec2(centerX, centerY);

                std::map<std::pair<int, int>, std::vector<std::string>> graphLayers;
                for (const auto& [id, node] : codeGraph.GetNodes())
                {
                    if (!visibleNodeIds.contains(id)) continue;
                    const auto depth = nodeDepth.find(id);
                    if (depth != nodeDepth.end() && depth->second > 0)
                        graphLayers[{nodeSide[id], depth->second}].push_back(id);
                }
                for (const auto& [layer, ids] : graphLayers)
                {
                    const int side = layer.first;
                    const int depth = layer.second;
                    const float x = centerX + static_cast<float>(side * depth) * columnOffset;
                    const float count = static_cast<float>(ids.size());
                    const float spacing = std::min(76.0F * zoom,
                        std::max(56.0F * zoom,
                            (canvasSize.y - nodeHeight - 16.0F * zoom) /
                                std::max(1.0F, count)));
                    for (std::size_t i = 0; i < ids.size(); ++i)
                    {
                        const float y = centerY + (static_cast<float>(i) - (count - 1.0F) * 0.5F) * spacing;
                        nodeCenters[ids[i]] = ImVec2(x, y);
                    }
                }

                float fallbackY = centerY - canvasSize.y * 0.5F * zoom + 34.0F * zoom;
                for (const auto& [id, node] : codeGraph.GetNodes())
                {
                    if (!visibleNodeIds.contains(id)) continue;
                    if (!nodeCenters.contains(id))
                    {
                        nodeCenters[id] = ImVec2(centerX, fallbackY);
                        fallbackY += nodeHeight + 8.0F * zoom;
                    }
                }

                for (const auto& [edgeId, edge] : codeGraph.GetEdges())
                {
                    (void)edgeId;
                    const auto from = nodeCenters.find(edge.from);
                    const auto to = nodeCenters.find(edge.to);
                    if (from == nodeCenters.end() || to == nodeCenters.end() ||
                        !visibleNodeIds.contains(edge.from) || !visibleNodeIds.contains(edge.to)) continue;
                    const ImVec2 start(from->second.x + (from->second.x < to->second.x ? nodeWidth * 0.5F : -nodeWidth * 0.5F),
                        from->second.y);
                    const ImVec2 finish(to->second.x + (from->second.x < to->second.x ? -nodeWidth * 0.5F : nodeWidth * 0.5F),
                        to->second.y);
                    if (edge.kind == CodeGraphRelationshipKind::Inheritance)
                    {
                        const ImVec2 delta(finish.x - start.x, finish.y - start.y);
                        for (float t = 0.0F; t < 1.0F; t += 0.16F)
                        {
                            const float endT = std::min(1.0F, t + 0.08F);
                            drawList->AddLine(
                                ImVec2(start.x + delta.x * t, start.y + delta.y * t),
                                ImVec2(start.x + delta.x * endT, start.y + delta.y * endT),
                                IM_COL32(112, 145, 190, 220), 2.0F * zoom);
                        }
                    }
                    else drawList->AddLine(start, finish, IM_COL32(112, 145, 190, 220), 2.0F * zoom);
                    const float direction = finish.x >= start.x ? 1.0F : -1.0F;
                    const ImVec2 tip(finish.x, finish.y);
                    drawList->AddTriangleFilled(tip,
                        ImVec2(tip.x - direction * 9.0F * zoom, tip.y - 5.0F * zoom),
                        ImVec2(tip.x - direction * 9.0F * zoom, tip.y + 5.0F * zoom),
                        IM_COL32(150, 185, 230, 255));
                }

                for (const auto& [id, node] : codeGraph.GetNodes())
                {
                    if (!visibleNodeIds.contains(id)) continue;
                    const ImVec2 center = nodeCenters.at(id);
                    const ImVec2 minimum(center.x - nodeWidth * 0.5F, center.y - nodeHeight * 0.5F);
                    const ImVec2 maximum(center.x + nodeWidth * 0.5F, center.y + nodeHeight * 0.5F);
                    const bool selected = id == selectedNodeId;
                    const ImU32 fill = selected ? IM_COL32(48, 91, 145, 255) : IM_COL32(48, 55, 68, 255);
                    const ImU32 border = selected ? IM_COL32(125, 180, 245, 255) : IM_COL32(95, 108, 128, 255);
                    drawList->AddRectFilled(minimum, maximum, fill, 6.0F * zoom);
                    drawList->AddRect(minimum, maximum, border, 6.0F * zoom, 0,
                        selected ? 2.0F * zoom : 1.0F * zoom);
                    const std::string label = node.name.size() > 22 ? node.name.substr(0, 19) + "..." : node.name;
                    const ImVec2 textSize = ImGui::CalcTextSize(label.c_str());
                    drawList->AddText(ImVec2(center.x - textSize.x * 0.5F, center.y - textSize.y * 0.5F),
                        IM_COL32(240, 244, 250, 255), label.c_str());
                    if (ImGui::IsMouseHoveringRect(minimum, maximum))
                    {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                        ImGui::SetTooltip("%s\n%s", node.name.c_str(), node.uri.c_str());
                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
                            selectedNodeId = id;
                    }
                }
                ImGui::EndChild();
                ImGui::TextDisabled("Mouse wheel: zoom at cursor | Middle-drag: pan | Zoom buttons / Reset View are also available.");
            }

            ImGui::SeparatorText("Graph Nodes");
            if (codeGraph.GetNodes().empty()) ImGui::TextDisabled("No graph nodes yet.");
            for (const auto& [id, node] : codeGraph.GetNodes())
            {
                if (!matchesGraphFilter(node)) continue;
                const std::string label = node.name + "  (" + node.uri + ":" +
                    std::to_string(node.selectionRange.start.line + 1) + ")";
                if (ImGui::Selectable(label.c_str(), selectedNodeId == id))
                    selectedNodeId = id;
            }
            const auto selectedNode = codeGraph.GetNodes().find(selectedNodeId);
            if (selectedNode != codeGraph.GetNodes().end())
            {
                ImGui::TextDisabled("Selected: %s", selectedNode->second.name.c_str());
                ImGui::TextDisabled("Range: %d:%d - %d:%d",
                    selectedNode->second.range.start.line + 1,
                    selectedNode->second.range.start.character + 1,
                    selectedNode->second.range.end.line + 1,
                    selectedNode->second.range.end.character + 1);
                ImGui::BeginDisabled(awaitingCalls || !clangdSession->SupportsCallHierarchy());
                if (ImGui::Button("Collapse Selected Branch"))
                    collapsedNodes.insert(selectedNodeId);
                ImGui::SameLine();
                if (ImGui::Button("Expand Selected Node"))
                {
                    const auto toJsonPosition = [](const CodeGraphPosition& position)
                    {
                        return nlohmann::json{
                            {"line", position.line},
                            {"character", position.character}
                        };
                    };
                    const CodeGraphNode& node = selectedNode->second;
                    const nlohmann::json item = {
                        {"name", node.name},
                        {"kind", node.symbolKind},
                        {"uri", node.uri},
                        {"range", {
                            {"start", toJsonPosition(node.range.start)},
                            {"end", toJsonPosition(node.range.end)}
                        }},
                        {"selectionRange", {
                            {"start", toJsonPosition(node.selectionRange.start)},
                            {"end", toJsonPosition(node.selectionRange.end)}
                        }}
                    };
                    requestNodeCalls(item);
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                ImGui::BeginDisabled(awaitingCalls || !clangdSession->SupportsTypeHierarchy());
                if (ImGui::Button("Expand Type Relationships"))
                {
                    const CodeGraphNode& node = selectedNode->second;
                    typeHierarchySourceItem = {
                        {"name", node.name}, {"kind", node.symbolKind}, {"uri", node.uri},
                        {"range", {{"start", {{"line", node.range.start.line}, {"character", node.range.start.character}}},
                                   {"end", {{"line", node.range.end.line}, {"character", node.range.end.character}}}}},
                        {"selectionRange", {{"start", {{"line", node.selectionRange.start.line}, {"character", node.selectionRange.start.character}}},
                                            {"end", {{"line", node.selectionRange.end.line}, {"character", node.selectionRange.end.character}}}}}
                    };
                    typeHierarchySymbolId = selectedNodeId;
                    typeHierarchyPreparedItem = nlohmann::json();
                    typeHierarchyPending = clangdSession->RequestTypeHierarchy(
                        node.uri, node.selectionRange.start.line, node.selectionRange.start.character);
                    supertypesPending = false;
                    subtypesPending = false;
                    requestHadFailure = !typeHierarchyPending;
                    awaitingCalls = typeHierarchyPending;
                    status = typeHierarchyPending ? "Preparing type hierarchy..." : clangdSession->GetTypeHierarchyError();
                }
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (ImGui::Button("Open Source Location"))
                    (void)SDL_OpenURL(selectedNode->second.uri.c_str());
            }
            if (selectedNode != codeGraph.GetNodes().end())
            {
                ImGui::SeparatorText("Definitions");
                std::size_t selectedDefinitionCount = 0;
                for (const auto& [id, definition] : codeGraph.GetDefinitions())
                {
                    if (definition.symbolId != selectedNodeId) continue;
                    ++selectedDefinitionCount;
                    const std::string label = definition.uri + "  (" +
                        std::to_string(definition.selectionRange.start.line + 1) + ":" +
                        std::to_string(definition.selectionRange.start.character + 1) + ")";
                    if (ImGui::Selectable(label.c_str(), selectedDefinitionId == id))
                        selectedDefinitionId = id;
                    if (selectedDefinitionId == id)
                        ImGui::TextDisabled("Range: %d:%d - %d:%d | clangd LSP definition",
                            definition.range.start.line + 1,
                            definition.range.start.character + 1,
                            definition.range.end.line + 1,
                            definition.range.end.character + 1);
                }
                const CodeGraphCoverage selectedDefinitionCoverage =
                    codeGraph.GetDefinitionCoverage(selectedNodeId);
                if (definitionPending && selectedDefinitionCount == 0)
                    ImGui::TextDisabled("Loading definition locations...");
                else if (selectedDefinitionCount == 0 && selectedDefinitionCoverage == CodeGraphCoverage::Unqueried)
                    ImGui::TextDisabled("Definitions have not been queried for this symbol. Expand the node to query.");
                else if (selectedDefinitionCount == 0)
                    ImGui::TextDisabled("No definition locations returned for the selected symbol.");
                const auto selectedDefinition = codeGraph.GetDefinitions().find(selectedDefinitionId);
                const bool hasSelectedDefinition = selectedDefinition != codeGraph.GetDefinitions().end() &&
                    selectedDefinition->second.symbolId == selectedNodeId;
                ImGui::BeginDisabled(!hasSelectedDefinition);
                if (ImGui::Button("Open Definition File"))
                    (void)SDL_OpenURL(selectedDefinition->second.uri.c_str());
                ImGui::EndDisabled();
                ImGui::TextDisabled("Definition coverage: %s",
                    selectedDefinitionCoverage == CodeGraphCoverage::Complete ? "complete" :
                    selectedDefinitionCoverage == CodeGraphCoverage::Partial ? "partial" : "unqueried");
                if (selectedDefinitionCoverage == CodeGraphCoverage::Partial)
                    ImGui::TextWrapped("clangd did not provide a complete definition result for this symbol.");
            }
            ImGui::SeparatorText("Call and Inheritance Relationships");
            if (codeGraph.GetEdges().empty()) ImGui::TextDisabled("No call or inheritance relationships returned yet.");
            for (const auto& [id, edge] : codeGraph.GetEdges())
            {
                const auto from = codeGraph.GetNodes().find(edge.from);
                const auto to = codeGraph.GetNodes().find(edge.to);
                if (from == codeGraph.GetNodes().end() || to == codeGraph.GetNodes().end()) continue;
                if (edge.kind == CodeGraphRelationshipKind::Inheritance)
                    ImGui::BulletText("Inheritance: %s -> %s", from->second.name.c_str(), to->second.name.c_str());
                else
                    ImGui::BulletText("Call: %s -> %s  (%zu call site(s))",
                        from->second.name.c_str(), to->second.name.c_str(), edge.callSites.size());
            }
            if (!clangdSession->GetIncomingCallsError().empty())
                ImGui::TextWrapped("Incoming query: %s", clangdSession->GetIncomingCallsError().c_str());
            if (!clangdSession->GetOutgoingCallsError().empty())
                ImGui::TextWrapped("Outgoing query: %s", clangdSession->GetOutgoingCallsError().c_str());
            if (!clangdSession->GetTypeHierarchyError().empty())
                ImGui::TextWrapped("Type hierarchy query: %s", clangdSession->GetTypeHierarchyError().c_str());
            if (!clangdSession->GetSupertypesError().empty())
                ImGui::TextWrapped("Base-class query: %s", clangdSession->GetSupertypesError().c_str());
            if (!clangdSession->GetSubtypesError().empty())
                ImGui::TextWrapped("Derived-class query: %s", clangdSession->GetSubtypesError().c_str());
            ImGui::TextDisabled("Coverage: incoming %s | outgoing %s | definitions %s | bases %s | derived %s",
                codeGraph.GetIncomingCoverage() == CodeGraphCoverage::Complete ? "complete" :
                codeGraph.GetIncomingCoverage() == CodeGraphCoverage::Partial ? "partial" : "unqueried",
                codeGraph.GetOutgoingCoverage() == CodeGraphCoverage::Complete ? "complete" :
                codeGraph.GetOutgoingCoverage() == CodeGraphCoverage::Partial ? "partial" : "unqueried",
                codeGraph.GetDefinitionCoverage(selectedNodeId) == CodeGraphCoverage::Complete ? "complete" :
                codeGraph.GetDefinitionCoverage(selectedNodeId) == CodeGraphCoverage::Partial ? "partial" : "unqueried",
                codeGraph.GetSupertypeCoverage(selectedNodeId) == CodeGraphCoverage::Complete ? "complete" :
                codeGraph.GetSupertypeCoverage(selectedNodeId) == CodeGraphCoverage::Partial ? "partial" : "unqueried",
                codeGraph.GetSubtypeCoverage(selectedNodeId) == CodeGraphCoverage::Complete ? "complete" :
                codeGraph.GetSubtypeCoverage(selectedNodeId) == CodeGraphCoverage::Partial ? "partial" : "unqueried");
        }
    }
    ImGui::End();
}
} // namespace ember
