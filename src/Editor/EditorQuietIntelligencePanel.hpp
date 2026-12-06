#pragma once

#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"
#include "Editor/QuietIntelligenceModel.hpp"

#include <string>
#include <vector>

namespace ember
{
class EditorQuietIntelligencePanel
{
public:
    static void Draw(
        bool visible, ClangdSession* clangdSession,
        const std::string& selectedNodeId, const std::string& includeContextId,
        nlohmann::json& preparedItem,
        CodeGraphDataModel& codeGraph,
        bool& incomingPending, bool& outgoingPending, bool& definitionPending,
        bool& awaitingCalls, std::vector<std::string>& dismissedSuggestionIds);
};
} // namespace ember
