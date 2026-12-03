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
 g.Clear();Check(g.GetNodes().empty()&&g.GetEdges().empty()&&g.GetDefinitions().empty()&&g.GetDefinitionCoverage()==ember::CodeGraphCoverage::Unqueried&&g.GetDefinitionCoverage(id)==ember::CodeGraphCoverage::Unqueried&&g.GetIncomingCoverage()==ember::CodeGraphCoverage::Unqueried,"clears data and resets coverage");
 return failures==0?0:1;
}
