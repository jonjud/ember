#pragma once

#include "Editor/CodeGraphDataModel.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ember
{
enum class QuietIntelligenceAction
{
    FindDefinition,
    InspectCallers,
    InspectCallees,
    ValidateActiveScript,
    OpenRelatedIncludeFile
};

struct QuietIntelligenceContext
{
    bool languageServiceReady = false;
    std::string selectedSymbolId;
    std::string selectedSymbolName;
    std::string selectedSymbolUri;
    CodeGraphRange selectedSymbolRange;
    CodeGraphCoverage definitionCoverage = CodeGraphCoverage::Unqueried;
    CodeGraphCoverage incomingCallsCoverage = CodeGraphCoverage::Unqueried;
    CodeGraphCoverage outgoingCallsCoverage = CodeGraphCoverage::Unqueried;
    std::vector<std::string> dismissedSuggestionIds;
};

struct QuietIntelligenceDocumentContext
{
    std::string documentPath;
    int caretLine = 0;
    int caretColumn = 0;
    bool isScript = false;
    bool isDirty = false;
    bool hasCurrentValidation = false;
    std::vector<std::string> dismissedSuggestionIds;
};

struct QuietIntelligenceEvidence
{
    std::string sourceUri;
    CodeGraphRange sourceRange;
    std::string description;
    std::string includingFileUri;
    std::string targetFileUri;
    std::string compileContextId;
    std::string relatedFileUri;
};

struct QuietIntelligenceSuggestion
{
    std::string id;
    QuietIntelligenceAction action = QuietIntelligenceAction::FindDefinition;
    std::string title;
    std::string explanation;
    QuietIntelligenceEvidence evidence;
};

class QuietIntelligenceModel
{
public:
    // Produces quiet, user-invoked next-step suggestions from an already selected
    // compiler-backed symbol. This function never issues language-server requests.
    [[nodiscard]] static std::vector<QuietIntelligenceSuggestion> Evaluate(
        const QuietIntelligenceContext& context, std::size_t maximumSuggestions = 3);

    // Uses only the active editor's bounded document/caret/validation state.
    // It does not require clangd and never runs validation itself.
    [[nodiscard]] static std::vector<QuietIntelligenceSuggestion> EvaluateDocument(
        const QuietIntelligenceDocumentContext& context,
        std::size_t maximumSuggestions = 1);

    // Reuses only complete, already-loaded include edges from the matching compile
    // context. It performs no I/O, traversal or language-server requests.
    [[nodiscard]] static std::vector<QuietIntelligenceSuggestion> EvaluateIncludes(
        const QuietIntelligenceContext& context, const CodeGraphDataModel& codeGraph,
        const std::string& compileContextId, std::size_t maximumSuggestions = 1);
};
} // namespace ember
