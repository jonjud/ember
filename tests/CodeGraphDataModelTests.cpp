#include "Editor/CodeGraphDataModel.hpp"
#include <algorithm>
#include <iostream>
namespace {
int failures=0;
void Check(bool ok,const char* label){if(ok)std::cout<<"[PASS] "<<label<<'\n';else{std::cerr<<"[FAIL] "<<label<<'\n';++failures;}}
nlohmann::json R(int a,int b){return {{"start",{{"line",0},{"character",a}}},{"end",{{"line",0},{"character",b}}}};}
nlohmann::json S(const char* n,const char* u,int a,int b){return {{"name",n},{"kind",12},{"uri",u},{"range",R(a,b)},{"selectionRange",R(a,b)}};}
}
int main(){
 ember::CodeGraphDataModel g;auto selected=S("selected","file:///main.cpp",0,12),caller=S("caller","file:///caller.cpp",0,6),callee=S("callee","file:///callee.cpp",0,5);std::string id;
 Check(g.AddSymbol(selected,&id)&&!id.empty(),"creates stable symbol identity");
 Check(g.AddSymbol(selected)&&g.GetNodes().size()==1,"deduplicates identical symbols");
 Check(g.AddIncomingCalls(selected,nlohmann::json::array({{{"from",caller},{"fromRanges",nlohmann::json::array({R(2,4),R(7,9)})}}}),ember::CodeGraphCoverage::Partial),"imports incoming calls");
 Check(g.AddOutgoingCalls(selected,nlohmann::json::array({{{"to",callee},{"fromRanges",nlohmann::json::array({R(3,8)})}}})),"imports outgoing calls");
 Check(g.GetNodes().size()==3&&g.GetEdges().size()==2,"stores directed edges and all endpoint nodes");
 auto definitionLocations=nlohmann::json::array({
  {{"uri","file:///implementation.cpp"},{"range",R(10,30)}},
  {{"targetUri","file:///linked.cpp"},{"targetRange",R(12,35)},{"targetSelectionRange",R(16,30)}}
 });
 Check(g.AddDefinitionLocations(selected,definitionLocations,ember::CodeGraphCoverage::Partial),"imports Location and LocationLink definition results");
 Check(g.GetDefinitions().size()==2,"retains each definition target URI and source range");
 Check(std::all_of(g.GetDefinitions().begin(),g.GetDefinitions().end(),[&](const auto& entry){return entry.second.symbolId==id;}),
  "associates every definition target with its declaring symbol");
 Check(g.GetDefinitionCoverage()==ember::CodeGraphCoverage::Partial,"tracks latest definition lookup coverage");
 Check(g.GetDefinitionCoverage(id)==ember::CodeGraphCoverage::Partial,"tracks definition coverage for the queried symbol");
 std::string callerId;Check(g.AddSymbol(caller,&callerId)&&g.GetDefinitionCoverage(callerId)==ember::CodeGraphCoverage::Unqueried,
  "keeps unqueried definition coverage distinct for other symbols");
 Check(g.AddDefinitionLocations(selected,definitionLocations,ember::CodeGraphCoverage::Partial)&&g.GetDefinitions().size()==2,"deduplicates repeated definition locations");
 const auto definitionsBefore=g.GetDefinitions().size();
 auto malformedDefinitions=nlohmann::json::array({{{"uri","file:///bad.cpp"},{"range",R(9,3)}}});
 Check(!g.AddDefinitionLocations(selected,malformedDefinitions)&&g.GetDefinitions().size()==definitionsBefore&&
  g.GetDefinitionCoverage(id)==ember::CodeGraphCoverage::Partial,
  "rejects malformed definition batches without mutating existing links or coverage");
 Check(g.AddDefinitionLocations(selected,nlohmann::json::array())&&g.GetDefinitions().empty()&&
  g.GetDefinitionCoverage(id)==ember::CodeGraphCoverage::Complete,
  "replaces old definition targets when a later query returns no locations");
 Check(g.GetIncomingCoverage()==ember::CodeGraphCoverage::Partial&&g.GetOutgoingCoverage()==ember::CodeGraphCoverage::Complete,"tracks partial and complete coverage separately");
 auto animal=nlohmann::json{{"name","Animal"},{"kind",5},{"uri","file:///zoo.cpp"},{"range",R(10,30)},{"selectionRange",R(10,16)}};
 auto dog=nlohmann::json{{"name","Dog"},{"kind",5},{"uri","file:///zoo.cpp"},{"range",R(32,48)},{"selectionRange",R(32,35)}};
 auto cat=nlohmann::json{{"name","Cat"},{"kind",5},{"uri","file:///zoo.cpp"},{"range",R(50,66)},{"selectionRange",R(50,53)}};
 std::string animalId,dogId;
 Check(g.AddSymbol(animal,&animalId,ember::CodeGraphProvenance::ClangdTypeHierarchy)&&g.AddSymbol(dog,&dogId,ember::CodeGraphProvenance::ClangdTypeHierarchy),"adds type-hierarchy symbols with distinct provenance");
 Check(g.AddSupertypes(dog,nlohmann::json::array({animal}),ember::CodeGraphCoverage::Complete),"imports compiler-confirmed base-class relationships");
 Check(g.AddSubtypes(animal,nlohmann::json::array({dog,cat}),ember::CodeGraphCoverage::Partial),"imports direct derived-class relationships");
 Check(g.GetSupertypeCoverage(dogId)==ember::CodeGraphCoverage::Complete&&g.GetSubtypeCoverage(animalId)==ember::CodeGraphCoverage::Partial,"tracks base and derived query coverage independently per symbol");
 const auto inheritanceEdges=std::count_if(g.GetEdges().begin(),g.GetEdges().end(),[](const auto& entry){return entry.second.kind==ember::CodeGraphRelationshipKind::Inheritance;});
 Check(inheritanceEdges==2,"deduplicates direct inheritance edges");
 Check(std::all_of(g.GetEdges().begin(),g.GetEdges().end(),[](const auto& entry){return entry.second.kind!=ember::CodeGraphRelationshipKind::Inheritance||entry.second.provenance==ember::CodeGraphProvenance::ClangdTypeHierarchy;}),"records clangd type-hierarchy provenance on inheritance edges");
 auto duplicate=nlohmann::json::array({{{"from",caller},{"fromRanges",nlohmann::json::array({R(2,4)})}}});
 Check(g.AddIncomingCalls(selected,duplicate)&&g.GetEdges().begin()->second.callSites.size()==2,"merges duplicate edges and call-site ranges");
 const auto nodeCount=g.GetNodes().size(),edgeCount=g.GetEdges().size();
 const auto malformed=nlohmann::json::array({
  {{"from",S("newCaller","file:///new.cpp",0,4)},{"fromRanges",nlohmann::json::array({R(1,2)})}},
  {{"from",S("badCaller","file:///bad.cpp",0,4)},{"fromRanges",nlohmann::json::array({R(8,3)})}}
 });
 Check(!g.AddIncomingCalls(selected,malformed),"rejects malformed call batches");
 Check(g.GetNodes().size()==nodeCount&&g.GetEdges().size()==edgeCount&&g.GetIncomingCoverage()==ember::CodeGraphCoverage::Complete,
  "malformed batches leave graph data and coverage unchanged");
 auto bad=selected;bad["selectionRange"]=R(20,25);
 Check(!g.AddSymbol(bad)&&!g.GetError().empty(),"rejects selection ranges outside symbol range");

 const std::string mainUri="file:///project/main.cpp",configA="file:///project/main.cpp#config-a",configB="file:///project/main.cpp#config-b";
 const auto linksA=nlohmann::json::array({
  {{"range",R(1,18)},{"target","file:///project/include/shared.hpp"}},
  {{"range",R(30,48)},{"target","file:///project/include/platform_a.hpp"}},
  {{"range",R(1,18)},{"target","file:///project/include/shared.hpp"}}
 });
 const auto linksB=nlohmann::json::array({
  {{"range",R(1,18)},{"target","file:///project/include/shared.hpp"}},
  {{"range",R(30,48)},{"target","file:///project/include/platform_b.hpp"}}
 });
 Check(g.AddDocumentLinks(mainUri,configA,linksA,ember::CodeGraphCoverage::Complete),"imports resolved document links as include edges");
 const auto matchingInclude=std::find_if(g.GetIncludeEdges().begin(),g.GetIncludeEdges().end(),[&](const auto& entry){return entry.second.compileContextId==configA&&entry.second.targetFileUri=="file:///project/include/shared.hpp";});
 Check(matchingInclude!=g.GetIncludeEdges().end()&&matchingInclude->second.includingFileUri==mainUri&&
  matchingInclude->second.linkRange.start.character==1&&matchingInclude->second.linkRange.end.character==18,
  "retains include endpoints, source range and opaque compile context");
 Check(g.GetIncludeEdges().size()==2&&g.GetIncludeCoverage(mainUri,configA)==ember::CodeGraphCoverage::Complete&&
  std::all_of(g.GetIncludeEdges().begin(),g.GetIncludeEdges().end(),[](const auto& entry){return entry.second.provenance==ember::CodeGraphProvenance::ClangdDocumentLink;}),
  "stores include edges with complete per-configuration coverage");
 Check(g.AddDocumentLinks(mainUri,configB,linksB,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==4,
  "keeps configuration-specific targets separate for the same source document");
 const auto partialLinks=nlohmann::json::array({
  {{"range",R(50,62)},{"target","file:///project/include/known.hpp"}},
  {{"range",R(70,82)}}
 });
 Check(g.AddDocumentLinks(mainUri,configA,partialLinks,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==3&&
  g.GetIncludeCoverage(mainUri,configA)==ember::CodeGraphCoverage::Partial&&
  g.GetUnresolvedIncludeCount(mainUri,configA)==1,
  "records unresolved links as partial coverage without inventing an edge");
 const auto includeCountBefore=g.GetIncludeEdges().size();
 const auto malformedLinks=nlohmann::json::array({{{"range",R(90,80)},{"target","file:///project/include/bad.hpp"}}});
 Check(!g.AddDocumentLinks(mainUri,configA,malformedLinks,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==includeCountBefore&&
  g.GetIncludeCoverage(mainUri,configA)==ember::CodeGraphCoverage::Partial&&g.GetUnresolvedIncludeCount(mainUri,configA)==1,
  "rejects malformed include batches atomically");
 const auto invalidTarget=nlohmann::json::array({{{"range",R(90,95)},{"target","https://example.com/header"}}});
 Check(!g.AddDocumentLinks(mainUri,configA,invalidTarget,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==includeCountBefore,
  "rejects non-file document-link targets");
 const auto nullTarget=nlohmann::json::array({{{"range",R(90,95)},{"target",nullptr}}});
 Check(!g.AddDocumentLinks(mainUri,configA,nullTarget,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==includeCountBefore,
  "rejects explicit null targets as malformed");
 Check(g.AddDocumentLinks(mainUri,configA,nlohmann::json::array(),ember::CodeGraphCoverage::Complete)&&
  g.GetIncludeCoverage(mainUri,configA)==ember::CodeGraphCoverage::Partial&&
  g.GetUnresolvedIncludeCount(mainUri,configA)==0,
  "replaces a previous include result with an empty result without claiming complete coverage");
 Check(g.GetIncludeCoverage(mainUri,"not-queried")==ember::CodeGraphCoverage::Unqueried,
  "keeps include coverage independent for unqueried configurations");
 Check(!g.AddDocumentLinks("not-a-file-uri",configA,linksA,ember::CodeGraphCoverage::Complete)&&g.GetIncludeEdges().size()==2,
  "rejects non-file source document URIs");
 g.Clear();Check(g.GetNodes().empty()&&g.GetEdges().empty()&&g.GetDefinitions().empty()&&g.GetIncludeEdges().empty()&&g.GetIncludeCoverage(mainUri,configA)==ember::CodeGraphCoverage::Unqueried&&g.GetUnresolvedIncludeCount(mainUri,configA)==0&&g.GetDefinitionCoverage()==ember::CodeGraphCoverage::Unqueried&&g.GetDefinitionCoverage(id)==ember::CodeGraphCoverage::Unqueried&&g.GetIncomingCoverage()==ember::CodeGraphCoverage::Unqueried&&g.GetSupertypeCoverage(animalId)==ember::CodeGraphCoverage::Unqueried&&g.GetSubtypeCoverage(animalId)==ember::CodeGraphCoverage::Unqueried,"clears data and resets coverage");
 return failures==0?0:1;
}
