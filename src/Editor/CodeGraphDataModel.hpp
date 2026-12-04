#pragma once
#include <cstddef>
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
namespace ember {
struct CodeGraphPosition { int line=0; int character=0; friend bool operator==(const CodeGraphPosition&, const CodeGraphPosition&)=default; };
struct CodeGraphRange { CodeGraphPosition start; CodeGraphPosition end; friend bool operator==(const CodeGraphRange&, const CodeGraphRange&)=default; };
enum class CodeGraphProvenance { ClangdCallHierarchy, ClangdDefinition, ClangdTypeHierarchy, ClangdDocumentLink };
enum class CodeGraphRelationshipKind { Call, Inheritance };
enum class CodeGraphCoverage { Unqueried, Complete, Partial };
struct CodeGraphIncludeEdge {
 std::string id,includingFileUri,targetFileUri,compileConfigurationId;
 CodeGraphRange directiveRange;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdDocumentLink;
};
struct CodeGraphNode {
 std::string id,name,uri; int symbolKind=0; CodeGraphRange range,selectionRange;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdCallHierarchy;
};
struct CodeGraphEdge {
 std::string id,from,to; std::vector<CodeGraphRange> callSites;
 CodeGraphProvenance provenance=CodeGraphProvenance::ClangdCallHierarchy;
 CodeGraphRelationshipKind kind=CodeGraphRelationshipKind::Call;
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
 const std::map<std::string,CodeGraphIncludeEdge>& GetIncludeEdges() const noexcept{return m_includeEdges;}
 CodeGraphCoverage GetIncludeCoverage(const std::string& documentUri,const std::string& compileConfigurationId) const noexcept;
 std::size_t GetUnresolvedIncludeCount(const std::string& documentUri,const std::string& compileConfigurationId) const noexcept;
 CodeGraphCoverage GetSupertypeCoverage(const std::string& id) const noexcept{const auto it=m_supertypeCoverageBySymbol.find(id);return it==m_supertypeCoverageBySymbol.end()?CodeGraphCoverage::Unqueried:it->second;}
 CodeGraphCoverage GetSubtypeCoverage(const std::string& id) const noexcept{const auto it=m_subtypeCoverageBySymbol.find(id);return it==m_subtypeCoverageBySymbol.end()?CodeGraphCoverage::Unqueried:it->second;}
 CodeGraphCoverage GetIncomingCoverage() const noexcept{return m_incomingCoverage;}
 CodeGraphCoverage GetOutgoingCoverage() const noexcept{return m_outgoingCoverage;}
 CodeGraphCoverage GetDefinitionCoverage() const noexcept{return m_definitionCoverage;}
 CodeGraphCoverage GetDefinitionCoverage(const std::string& symbolId) const noexcept{const auto it=m_definitionCoverageBySymbol.find(symbolId);return it==m_definitionCoverageBySymbol.end()?CodeGraphCoverage::Unqueried:it->second;}
 const std::string& GetError() const noexcept{return m_error;}
 bool AddSymbol(const nlohmann::json& item,std::string* nodeId=nullptr,CodeGraphProvenance provenance=CodeGraphProvenance::ClangdCallHierarchy);
 bool AddIncomingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddOutgoingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddDefinitionLocations(const nlohmann::json& selected,const nlohmann::json& locations,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddSupertypes(const nlohmann::json& selected,const nlohmann::json& supertypes,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddSubtypes(const nlohmann::json& selected,const nlohmann::json& subtypes,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 bool AddDocumentLinks(const std::string& documentUri,const std::string& compileConfigurationId,const nlohmann::json& links,CodeGraphCoverage coverage=CodeGraphCoverage::Complete);
 void Clear() noexcept;
private:
 bool ReadSymbol(const nlohmann::json& item,CodeGraphNode& node);
 bool AddEdge(const CodeGraphNode& from,const CodeGraphNode& to,const nlohmann::json& ranges);
 bool AddInheritanceEdge(const CodeGraphNode& base,const CodeGraphNode& derived);
 std::map<std::string,CodeGraphNode> m_nodes;
 std::map<std::string,CodeGraphEdge> m_edges;
 std::map<std::string,CodeGraphDefinitionLocation> m_definitions;
 std::map<std::string,CodeGraphIncludeEdge> m_includeEdges;
 std::map<std::string,CodeGraphCoverage> m_includeCoverageByContext;
 std::map<std::string,std::size_t> m_unresolvedIncludeCountByContext;
 std::map<std::string,CodeGraphCoverage> m_supertypeCoverageBySymbol,m_subtypeCoverageBySymbol;
 CodeGraphCoverage m_incomingCoverage=CodeGraphCoverage::Unqueried,m_outgoingCoverage=CodeGraphCoverage::Unqueried,m_definitionCoverage=CodeGraphCoverage::Unqueried;
 std::map<std::string,CodeGraphCoverage> m_definitionCoverageBySymbol;
 std::string m_error;
};
}
