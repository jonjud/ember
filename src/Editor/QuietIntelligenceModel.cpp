#include "Editor/QuietIntelligenceModel.hpp"

#include <algorithm>
#include <utility>

namespace ember
{
namespace
{
bool IsValidRange(const CodeGraphRange& range)
{
    if (range.start.line < 0 || range.start.character < 0 ||
        range.end.line < 0 || range.end.character < 0)
        return false;
    return range.end.line > range.start.line ||
        (range.end.line == range.start.line &&
         range.end.character >= range.start.character);
}

bool WasDismissed(const std::vector<std::string>& dismissedIds, const std::string& id)
{
    return std::find(dismissedIds.begin(), dismissedIds.end(), id) != dismissedIds.end();
}

bool WasDismissed(const QuietIntelligenceContext& context, const std::string& id)
{
    return WasDismissed(context.dismissedSuggestionIds, id);
}
} // namespace

std::vector<QuietIntelligenceSuggestion> QuietIntelligenceModel::Evaluate(
    const QuietIntelligenceContext& context, std::size_t maximumSuggestions)
{
    std::vector<QuietIntelligenceSuggestion> suggestions;
    if (maximumSuggestions == 0 || !context.languageServiceReady ||
        context.selectedSymbolId.empty() || context.selectedSymbolName.empty() ||
        context.selectedSymbolUri.empty() || !IsValidRange(context.selectedSymbolRange))
        return suggestions;

    const auto add = [&](QuietIntelligenceAction action, const char* suffix,
                         const char* title, const char* explanation)
    {
        const std::string id = std::string(suffix) + ":" + context.selectedSymbolId;
        if (WasDismissed(context, id) || suggestions.size() >= maximumSuggestions)
            return;
        suggestions.push_back({
            id,
            action,
            title,
            explanation,
            {
                context.selectedSymbolUri,
                context.selectedSymbolRange,
                "Selected symbol reported by the configured language service.",
                {}, {}, {}, {}
            }
        });
    };

    // Stable ordering keeps the quiet panel predictable across frames.
    if (context.definitionCoverage == CodeGraphCoverage::Unqueried)
        add(QuietIntelligenceAction::FindDefinition, "definition", "Find definition",
            "The selected symbol has not been checked for a definition yet.");
    if (context.incomingCallsCoverage == CodeGraphCoverage::Unqueried)
        add(QuietIntelligenceAction::InspectCallers, "callers", "Inspect callers",
            "The selected symbol has not been checked for incoming calls yet.");
    if (context.outgoingCallsCoverage == CodeGraphCoverage::Unqueried)
        add(QuietIntelligenceAction::InspectCallees, "callees", "Inspect callees",
            "The selected symbol has not been checked for outgoing calls yet.");

    return suggestions;
}

std::vector<QuietIntelligenceSuggestion> QuietIntelligenceModel::EvaluateDocument(
    const QuietIntelligenceDocumentContext& context, std::size_t maximumSuggestions)
{
    std::vector<QuietIntelligenceSuggestion> suggestions;
    if (maximumSuggestions == 0 || !context.isScript || !context.isDirty ||
        context.hasCurrentValidation || context.documentPath.empty() ||
        context.caretLine < 0 || context.caretColumn < 0)
        return suggestions;

    const std::string id = "validate-script:" + context.documentPath + ":" +
        std::to_string(context.caretLine) + ":" + std::to_string(context.caretColumn);
    if (WasDismissed(context.dismissedSuggestionIds, id))
        return suggestions;

    const CodeGraphRange caretRange{
        {context.caretLine, context.caretColumn},
        {context.caretLine, context.caretColumn}
    };
    suggestions.push_back({
        id,
        QuietIntelligenceAction::ValidateActiveScript,
        "Validate the edited script",
        "This script has unsaved edits and no validation result for the current text.",
        {
            context.documentPath,
            caretRange,
            "Active Script Source Editor document and current caret position.",
            {}, {}, {}, {}
        }
    });
    return suggestions;
}

std::vector<QuietIntelligenceSuggestion> QuietIntelligenceModel::EvaluateIncludes(
    const QuietIntelligenceContext& context, const CodeGraphDataModel& codeGraph,
    const std::string& compileContextId, std::size_t maximumSuggestions)
{
    std::vector<QuietIntelligenceSuggestion> suggestions;
    if (maximumSuggestions == 0 || !context.languageServiceReady ||
        context.selectedSymbolId.empty() || context.selectedSymbolName.empty() ||
        context.selectedSymbolUri.empty() || compileContextId.empty() ||
        !IsValidRange(context.selectedSymbolRange))
        return suggestions;

    // Include edges are kept in an ordered map, so the single result is stable.
    // Only complete evidence in the exact active compile context is eligible.
    for (const auto& [edgeId, edge] : codeGraph.GetIncludeEdges())
    {
        if (edge.compileContextId != compileContextId ||
            edge.provenance != CodeGraphProvenance::ClangdDocumentLink ||
            edge.includingFileUri.empty() || edge.targetFileUri.empty() ||
            !IsValidRange(edge.linkRange) ||
            edge.linkRange.start == edge.linkRange.end ||
            codeGraph.GetIncludeCoverage(edge.includingFileUri, compileContextId) !=
                CodeGraphCoverage::Complete)
            continue;

        const bool selectedIsIncludingFile =
            edge.includingFileUri == context.selectedSymbolUri;
        const bool selectedIsIncludedFile =
            edge.targetFileUri == context.selectedSymbolUri;
        if (!selectedIsIncludingFile && !selectedIsIncludedFile)
            continue;

        const std::string relatedFileUri = selectedIsIncludingFile
            ? edge.targetFileUri : edge.includingFileUri;
        const std::string id = "related-include:" + context.selectedSymbolId + ":" +
            compileContextId + ":" + edgeId;
        if (WasDismissed(context, id))
            continue;

        suggestions.push_back({
            id,
            QuietIntelligenceAction::OpenRelatedIncludeFile,
            "Open related include file",
            "This file is directly connected by an include relationship already observed in the current compile context. The relationship does not prove that the included file defines or owns the selected symbol.",
            {
                edge.includingFileUri,
                edge.linkRange,
                "Resolved clangd document-link include edge from the current compile context.",
                edge.includingFileUri,
                edge.targetFileUri,
                relatedFileUri,
                edge.compileContextId
            }
        });
        break;
    }
    return suggestions;
}
} // namespace ember
