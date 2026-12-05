#include "Editor/QuietIntelligenceModel.hpp"

#include <algorithm>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool condition, const char* label)
{
    if (condition) std::cout << "[PASS] " << label << '\n';
    else { std::cerr << "[FAIL] " << label << '\n'; ++failures; }
}

ember::QuietIntelligenceContext Context()
{
    ember::QuietIntelligenceContext context;
    context.languageServiceReady = true;
    context.selectedSymbolId = "symbol-123";
    context.selectedSymbolName = "Player::Update";
    context.selectedSymbolUri = "file:///project/Player.cpp";
    context.selectedSymbolRange = {{12, 4}, {18, 5}};
    return context;
}
}

int main()
{
    using namespace ember;
    auto context = Context();
    const auto suggestions = QuietIntelligenceModel::Evaluate(context);
    Check(suggestions.size() == 3, "offers the three bounded next-step suggestions");
    Check(suggestions[0].action == QuietIntelligenceAction::FindDefinition &&
        suggestions[1].action == QuietIntelligenceAction::InspectCallers &&
        suggestions[2].action == QuietIntelligenceAction::InspectCallees,
        "uses a stable, deterministic suggestion order");
    Check(suggestions[0].id == "definition:symbol-123" &&
        suggestions[0].evidence.sourceUri == context.selectedSymbolUri &&
        suggestions[0].evidence.sourceRange == context.selectedSymbolRange,
        "uses stable IDs and retains source evidence for the selected symbol");
    Check(!suggestions[0].explanation.empty() &&
        !suggestions[0].evidence.description.empty(),
        "provides a concise explanation and evidence description");

    context.dismissedSuggestionIds = {"callers:symbol-123"};
    const auto dismissed = QuietIntelligenceModel::Evaluate(context);
    Check(dismissed.size() == 2 &&
        std::none_of(dismissed.begin(), dismissed.end(), [](const auto& item)
            { return item.id == "callers:symbol-123"; }),
        "suppresses a dismissed suggestion for the current context");

    Check(QuietIntelligenceModel::Evaluate(Context(), 1).size() == 1,
        "respects the caller-provided suggestion limit");
    Check(QuietIntelligenceModel::Evaluate(Context(), 0).empty(),
        "returns no suggestions when the limit is zero");

    auto unavailable = Context();
    unavailable.languageServiceReady = false;
    Check(QuietIntelligenceModel::Evaluate(unavailable).empty(),
        "degrades quietly when the language service is unavailable");

    auto noSymbol = Context();
    noSymbol.selectedSymbolId.clear();
    Check(QuietIntelligenceModel::Evaluate(noSymbol).empty(),
        "does not invent suggestions without a selected symbol");

    auto invalidRange = Context();
    invalidRange.selectedSymbolRange = {{9, 8}, {8, 2}};
    Check(QuietIntelligenceModel::Evaluate(invalidRange).empty(),
        "rejects invalid source ranges instead of presenting false evidence");

    auto alreadyQueried = Context();
    alreadyQueried.definitionCoverage = CodeGraphCoverage::Complete;
    alreadyQueried.incomingCallsCoverage = CodeGraphCoverage::Partial;
    alreadyQueried.outgoingCallsCoverage = CodeGraphCoverage::Complete;
    Check(QuietIntelligenceModel::Evaluate(alreadyQueried).empty(),
        "does not repeat suggestions after a query has completed or become partial");

    return failures == 0 ? 0 : 1;
}
