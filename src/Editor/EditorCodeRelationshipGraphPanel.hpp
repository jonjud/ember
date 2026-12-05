#pragma once

#include "Editor/ClangdSession.hpp"
#include "Editor/CodeGraphDataModel.hpp"
#include "Editor/BoundedIncludeTraversalController.hpp"

#include <filesystem>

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
        std::string& status, nlohmann::json& preparedItem, CodeGraphDataModel& codeGraph);
};
} // namespace ember
