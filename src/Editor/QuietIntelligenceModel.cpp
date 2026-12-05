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

bool WasDismissed(const QuietIntelligenceContext& context, const std::string& id)
{
    return std::find(context.dismissedSuggestionIds.begin(),
        context.dismissedSuggestionIds.end(), id) != context.dismissedSuggestionIds.end();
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
                "Selected symbol reported by the configured language service."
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
} // namespace ember
