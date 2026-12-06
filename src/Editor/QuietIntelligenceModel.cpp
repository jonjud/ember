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
        (context.selectedSymbolUri.size() <= 7 ||
         context.selectedSymbolUri.rfind("file://", 0) != 0) ||
        !IsValidRange(context.selectedSymbolRange) || compileContextId.empty())
        return suggestions;

    for (const auto& [edgeId, edge] : codeGraph.GetIncludeEdges())
    {
        if (edge.compileContextId != compileContextId ||
            edge.includingFileUri.rfind("file://", 0) != 0 ||
            edge.targetFileUri.rfind("file://", 0) != 0 ||
            edge.includingFileUri == edge.targetFileUri ||
            !IsValidRange(edge.linkRange) ||
            codeGraph.GetIncludeCoverage(edge.includingFileUri, compileContextId) !=
                CodeGraphCoverage::Complete)
            continue;

        std::string relatedUri;
        if (edge.includingFileUri == context.selectedSymbolUri)
            relatedUri = edge.targetFileUri;
        else if (edge.targetFileUri == context.selectedSymbolUri)
            relatedUri = edge.includingFileUri;
        else
            continue;

        const std::string id = "include-related:" + context.selectedSymbolId + ":" + edgeId;
        if (WasDismissed(context, id))
            continue;

        suggestions.push_back({
            id,
            QuietIntelligenceAction::OpenRelatedIncludeFile,
            "Open related include file",
            "This file is directly connected by an already-observed include relationship. "
            "That relationship does not prove the related file defines or owns the selected symbol.",
            {
                edge.includingFileUri,
                edge.linkRange,
                "clangd document-link evidence; related file: " + relatedUri,
                edge.includingFileUri,
                edge.targetFileUri,
                edge.compileContextId,
                relatedUri
            }
        });
        if (suggestions.size() >= maximumSuggestions)
            break;
    }
    return suggestions;
}
} // namespace ember
