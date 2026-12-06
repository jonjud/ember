#include "Editor/EditorQuietIntelligencePanel.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

namespace ember
{
void EditorQuietIntelligencePanel::Draw(
    bool visible, ClangdSession* clangdSession,
    const std::string& selectedNodeId, const std::string& includeContextId,
    nlohmann::json& preparedItem,
    CodeGraphDataModel& codeGraph,
    bool& incomingPending, bool& outgoingPending, bool& definitionPending,
    bool& awaitingCalls, std::vector<std::string>& dismissedSuggestionIds)
{
    if (!visible) return;
    if (!ImGui::Begin("Quiet Intelligence"))
    {
        ImGui::End();
        return;
    }

    if (!clangdSession || clangdSession->GetState() != ClangdSession::State::Ready)
    {
        ImGui::TextDisabled("Start the optional language service to receive evidence-based suggestions.");
        ImGui::End();
        return;
    }

    const auto nodeIt = codeGraph.GetNodes().find(selectedNodeId);
    if (selectedNodeId.empty() || nodeIt == codeGraph.GetNodes().end())
    {
        ImGui::TextDisabled("Select and load a compiler-backed symbol in Code Relationship Graph.");
        ImGui::End();
        return;
    }

    const CodeGraphNode& node = nodeIt->second;
    QuietIntelligenceContext context;
    context.languageServiceReady = true;
    context.selectedSymbolId = node.id;
    context.selectedSymbolName = node.name;
    context.selectedSymbolUri = node.uri;
    context.selectedSymbolRange = node.selectionRange;
    context.definitionCoverage = codeGraph.GetDefinitionCoverage(node.id);
    context.incomingCallsCoverage = codeGraph.GetIncomingCoverage();
    context.outgoingCallsCoverage = codeGraph.GetOutgoingCoverage();
    context.dismissedSuggestionIds = dismissedSuggestionIds;

    const auto suggestions = QuietIntelligenceModel::Evaluate(context);
    const auto includeSuggestions = QuietIntelligenceModel::EvaluateIncludes(
        context, codeGraph, includeContextId);
    ImGui::Text("Context: %s", node.name.c_str());
    ImGui::TextDisabled("Suggestions use the selected symbol and current language-service coverage.");
    ImGui::Separator();

    if (suggestions.empty())
    {
        ImGui::TextDisabled("No relevant next step right now.");
    }
    else
    {
        for (const auto& suggestion : suggestions)
        {
            ImGui::PushID(suggestion.id.c_str());
            ImGui::TextWrapped("%s", suggestion.title.c_str());
            ImGui::TextWrapped("%s", suggestion.explanation.c_str());
            ImGui::TextDisabled("%s:%d",
                suggestion.evidence.sourceUri.c_str(),
                suggestion.evidence.sourceRange.start.line + 1);
            ImGui::BeginDisabled(awaitingCalls ||
                (suggestion.action == QuietIntelligenceAction::FindDefinition && definitionPending) ||
                (suggestion.action == QuietIntelligenceAction::InspectCallers && incomingPending) ||
                (suggestion.action == QuietIntelligenceAction::InspectCallees && outgoingPending));
            if (ImGui::Button("Run"))
            {
                preparedItem = nlohmann::json{
                    {"name", node.name}, {"uri", node.uri},
                    {"range", {
                        {"start", {{"line", node.range.start.line}, {"character", node.range.start.character}}},
                        {"end", {{"line", node.range.end.line}, {"character", node.range.end.character}}}
                    }},
                    {"selectionRange", {
                        {"start", {{"line", node.selectionRange.start.line}, {"character", node.selectionRange.start.character}}},
                        {"end", {{"line", node.selectionRange.end.line}, {"character", node.selectionRange.end.character}}}
                    }}
                };
                bool requested = false;
                switch (suggestion.action)
                {
                case QuietIntelligenceAction::FindDefinition:
                    definitionPending = clangdSession->RequestDefinition(preparedItem);
                    requested = definitionPending;
                    if (!requested)
                        (void)codeGraph.AddDefinitionLocations(preparedItem,
                            nlohmann::json::array(), CodeGraphCoverage::Partial);
                    break;
                case QuietIntelligenceAction::InspectCallers:
                    incomingPending = clangdSession->RequestIncomingCalls(preparedItem);
                    requested = incomingPending;
                    if (!requested)
                        (void)codeGraph.AddIncomingCalls(preparedItem,
                            nlohmann::json::array(), CodeGraphCoverage::Partial);
                    break;
                case QuietIntelligenceAction::InspectCallees:
                    outgoingPending = clangdSession->RequestOutgoingCalls(preparedItem);
                    requested = outgoingPending;
                    if (!requested)
                        (void)codeGraph.AddOutgoingCalls(preparedItem,
                            nlohmann::json::array(), CodeGraphCoverage::Partial);
                    break;
                case QuietIntelligenceAction::ValidateActiveScript:
                case QuietIntelligenceAction::OpenRelatedIncludeFile:
                    break;
                }
                awaitingCalls = awaitingCalls || requested;
            }
            ImGui::EndDisabled();
            ImGui::SameLine();
            if (ImGui::SmallButton("Dismiss"))
                dismissedSuggestionIds.push_back(suggestion.id);
            ImGui::Separator();
            ImGui::PopID();
        }
    }

    if (!includeSuggestions.empty())
    {
        ImGui::SeparatorText("Related File");
        for (const auto& suggestion : includeSuggestions)
        {
            ImGui::PushID(suggestion.id.c_str());
            ImGui::TextWrapped("%s", suggestion.title.c_str());
            ImGui::TextWrapped("%s", suggestion.explanation.c_str());
            ImGui::TextDisabled("Include: %s:%d",
                suggestion.evidence.includingFileUri.c_str(),
                suggestion.evidence.sourceRange.start.line + 1);
            ImGui::TextDisabled("Target: %s",
                suggestion.evidence.targetFileUri.c_str());
            if (ImGui::Button("Open Related File"))
                (void)SDL_OpenURL(suggestion.evidence.targetFileUri.c_str() ==
                    suggestion.evidence.includingFileUri
                    ? suggestion.evidence.targetFileUri.c_str()
                    : (suggestion.evidence.targetFileUri == node.uri
                        ? suggestion.evidence.includingFileUri.c_str()
                        : suggestion.evidence.targetFileUri.c_str()));
            ImGui::SameLine();
            if (ImGui::SmallButton("Dismiss"))
                dismissedSuggestionIds.push_back(suggestion.id);
            ImGui::PopID();
        }
    }
    ImGui::End();
}
} // namespace ember
