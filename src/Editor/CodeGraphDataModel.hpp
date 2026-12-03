#pragma once
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
namespace ember {
struct CodeGraphPosition { int line=0; int character=0; friend bool operator==(const CodeGraphPosition&, const CodeGraphPosition&)=default; };
struct CodeGraphRange { CodeGraphPosition start; CodeGraphPosition end; friend bool operator==(const CodeGraphRange&, const CodeGraphRange&)=default; };
enum class CodeGraphProvenance { ClangdCallHierarchy, ClangdDefinition };
enum class CodeGraphCoverage { Unqueried, Complete, Partial };
struct CodeGraphNode {
 std::string id,name,uri; int symbolKind=0; CodeGraphRange range,selectionRange;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdCallHierarchy;
};
struct CodeGraphEdge {
 std::string id,from,to; std::vector<CodeGraphRange> callSites;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdCallHierarchy;
};
struct CodeGraphDefinitionLocation {
 std::string id,symbolId,uri;
 CodeGraphRange range,selectionRange;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdDefinition;
};
class CodeGraphDataModel {
public:
 const std::map<std::string,CodeGraphNode>& GetNodes() const noexcept{return m_nodes;}
 const std::map<std::string,CodeGraphEdge>& GetEdges() const noexcept{return m_edges;}
 const std::map<std::string,CodeGraphDefinitionLocation>& GetDefinitions() const noexcept{return m_definitions;}
 CodeGraphCoverage GetIncomingCoverage() const noexcept{return m_incomingCoverage;}
 CodeGraphCoverage GetOutgoingCoverage() const noexcept{return m_outgoingCoverage;}
 CodeGraphCoverage GetDefinitionCoverage() const noexcept{return m_definitionCoverage;}
 CodeGraphCoverage GetDefinitionCoverage(const std::string& symbolId) const noexcept{const auto it=m_definitionCoverageBySymbol.find(symbolId);return it==m_definitionCoverageBySymbol.end()?CodeGraphCoverage::Unqueried:it->second;}
 const std::string& GetError() const noexcept{return m_error;}
 bool AddSymbol(const nlohmann::json& item,std::string* nodeId=nullptr);
 bool AddIncomingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddOutgoingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddDefinitionLocations(const nlohmann::json& selected,const nlohmann::json& locations,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 void Clear() noexcept;
private:
 bool ReadSymbol(const nlohmann::json& item,CodeGraphNode& node);
 bool AddEdge(const CodeGraphNode& from,const CodeGraphNode& to,const nlohmann::json& ranges);
 std::map<std::string,CodeGraphNode> m_nodes;
 std::map<std::string,CodeGraphEdge> m_edges;
 std::map<std::string,CodeGraphDefinitionLocation> m_definitions;
 CodeGraphCoverage m_incomingCoverage=CodeGraphCoverage::Unqueried,m_outgoingCoverage=CodeGraphCoverage::Unqueried,m_definitionCoverage=CodeGraphCoverage::Unqueried;
 std::map<std::string,CodeGraphCoverage> m_definitionCoverageBySymbol;
 std::string m_error;
};
}
