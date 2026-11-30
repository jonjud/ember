#pragma once

#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"

#include <string>
#include <unordered_set>

namespace ember
{
class EditorCodeRelationshipGraphPanel
{
public:
    static void Draw(
        bool& showGraph, ClangdSession* clangdSession,
        int& queryLine, int& queryCharacter, int& selectedSymbol,
        bool& awaitingCalls, bool& incomingPending, bool& outgoingPending,
        bool& requestHadFailure, std::string& selectedNodeId, char (&symbolFilter)[128],
        std::unordered_set<std::string>& collapsedNodes, float& zoom, float& panX, float& panY,
        std::string& status, nlohmann::json& preparedItem, CodeGraphDataModel& codeGraph);
};
} // namespace ember
