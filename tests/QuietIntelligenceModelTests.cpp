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

    QuietIntelligenceDocumentContext document;
    document.documentPath = "assets/scripts/player.lua";
    document.caretLine = 7;
    document.caretColumn = 12;
    document.isScript = true;
    document.isDirty = true;
    auto documentSuggestions = QuietIntelligenceModel::EvaluateDocument(document);
    Check(documentSuggestions.size() == 1 &&
        documentSuggestions.front().action == QuietIntelligenceAction::ValidateActiveScript,
        "suggests validation for an edited active Script without requiring clangd");
    Check(documentSuggestions.front().evidence.sourceUri == document.documentPath &&
        documentSuggestions.front().evidence.sourceRange.start == CodeGraphPosition{7, 12},
        "anchors the document suggestion to the active file and caret position");

    document.hasCurrentValidation = true;
    Check(QuietIntelligenceModel::EvaluateDocument(document).empty(),
        "does not repeat validation after the current text has a validation result");
    document.hasCurrentValidation = false;
    document.isDirty = false;
    Check(QuietIntelligenceModel::EvaluateDocument(document).empty(),
        "does not suggest validation for an unchanged saved document");
    document.isDirty = true;
    document.isScript = false;
    Check(QuietIntelligenceModel::EvaluateDocument(document).empty(),
        "does not apply the Script validation rule to other document types");
    document.isScript = true;
    document.caretLine = -1;
    Check(QuietIntelligenceModel::EvaluateDocument(document).empty(),
        "rejects invalid caret positions");
    document.caretLine = 7;
    document.dismissedSuggestionIds = {
        "validate-script:assets/scripts/player.lua:7:12"
    };
    Check(QuietIntelligenceModel::EvaluateDocument(document).empty(),
        "suppresses a dismissed active-document suggestion at the same caret");


    // Include-aware Quiet Intelligence consumes only complete in-memory graph facts.
    CodeGraphDataModel includeGraph;
    const std::string compileContext = "compile-db|file:///project/Player.cpp";
    nlohmann::json includeLinks = nlohmann::json::array();
    includeLinks.push_back({
        {"range", {
            {"start", {{"line", 2}, {"character", 0}}},
            {"end", {{"line", 2}, {"character", 24}}}
        }},
        {"target", "file:///project/Player.hpp"}
    });
    Check(includeGraph.AddDocumentLinks(
        "file:///project/Player.cpp", compileContext, includeLinks, CodeGraphCoverage::Complete),
        "accepts the complete include evidence fixture");
    const auto includeSuggestions = QuietIntelligenceModel::EvaluateIncludes(
        Context(), includeGraph, compileContext);
    Check(includeSuggestions.size() == 1 &&
        includeSuggestions.front().action == QuietIntelligenceAction::OpenRelatedIncludeFile,
        "offers one related-file suggestion for a directly connected include");
    Check(includeSuggestions.front().evidence.includingFileUri == "file:///project/Player.cpp" &&
        includeSuggestions.front().evidence.targetFileUri == "file:///project/Player.hpp" &&
        includeSuggestions.front().evidence.compileContextId == compileContext &&
        includeSuggestions.front().evidence.relatedFileUri == "file:///project/Player.hpp" &&
        includeSuggestions.front().evidence.sourceRange == CodeGraphRange{{2, 0}, {2, 24}},
        "preserves include endpoints, source range and compile-context evidence");
    Check(QuietIntelligenceModel::EvaluateIncludes(
        Context(), includeGraph, "another-compile-context").empty(),
        "suppresses include suggestions from another compile context");

    auto unrelatedSymbol = Context();
    unrelatedSymbol.selectedSymbolUri = "file:///project/Unrelated.cpp";
    Check(QuietIntelligenceModel::EvaluateIncludes(
        unrelatedSymbol, includeGraph, compileContext).empty(),
        "does not suggest files that are not directly connected to the selected symbol");

    auto targetSymbol = Context();
    targetSymbol.selectedSymbolUri = "file:///project/Player.hpp";
    const auto reverseInclude = QuietIntelligenceModel::EvaluateIncludes(
        targetSymbol, includeGraph, compileContext);
    Check(reverseInclude.size() == 1 &&
        reverseInclude.front().evidence.sourceUri == "file:///project/Player.cpp",
        "recognizes a selected symbol in the target file and retains the including-file evidence");

    const std::string includeSuggestionId = includeSuggestions.front().id;
    auto dismissedIncludeContext = Context();
    dismissedIncludeContext.dismissedSuggestionIds = {includeSuggestionId};
    Check(QuietIntelligenceModel::EvaluateIncludes(
        dismissedIncludeContext, includeGraph, compileContext).empty(),
        "suppresses a dismissed related-file suggestion");

    CodeGraphDataModel partialIncludeGraph;
    Check(partialIncludeGraph.AddDocumentLinks(
        "file:///project/Player.cpp", compileContext, includeLinks, CodeGraphCoverage::Partial),
        "accepts partial include coverage");
    Check(QuietIntelligenceModel::EvaluateIncludes(
        Context(), partialIncludeGraph, compileContext).empty(),
        "does not suggest navigation from partial include coverage");

    CodeGraphDataModel unresolvedIncludeGraph;
    nlohmann::json unresolvedLinks = nlohmann::json::array();
    unresolvedLinks.push_back({
        {"range", {
            {"start", {{"line", 3}, {"character", 0}}},
            {"end", {{"line", 3}, {"character", 18}}}
        }}
    });
    Check(unresolvedIncludeGraph.AddDocumentLinks(
        "file:///project/Player.cpp", compileContext, unresolvedLinks, CodeGraphCoverage::Complete),
        "accepts unresolved include evidence as partial coverage");
    Check(QuietIntelligenceModel::EvaluateIncludes(
        Context(), unresolvedIncludeGraph, compileContext).empty(),
        "suppresses unresolved include relationships");

    CodeGraphDataModel invalidIncludeGraph;
    nlohmann::json invalidLinks = nlohmann::json::array();
    invalidLinks.push_back({
        {"range", {
            {"start", {{"line", 4}, {"character", 9}}},
            {"end", {{"line", 4}, {"character", 2}}}
        }},
        {"target", "file:///project/Player.hpp"}
    });
    Check(!invalidIncludeGraph.AddDocumentLinks(
        "file:///project/Player.cpp", compileContext, invalidLinks, CodeGraphCoverage::Complete),
        "rejects invalid include source ranges before they reach Quiet Intelligence");
    Check(QuietIntelligenceModel::EvaluateIncludes(
        Context(), invalidIncludeGraph, compileContext).empty(),
        "does not emit suggestions without valid include-range evidence");
    Check(QuietIntelligenceModel::EvaluateIncludes(
        Context(), includeGraph, compileContext, 0).empty(),
        "respects a zero include-suggestion limit");

    return failures == 0 ? 0 : 1;
}
