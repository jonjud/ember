#include "Editor/CodeGraphDataModel.hpp"
#include <algorithm>
#include <sstream>
#include <utility>
namespace ember { namespace {
bool Position(const nlohmann::json& j,CodeGraphPosition& p){
 if(!j.is_object()||!j.contains("line")||!j["line"].is_number_integer()||!j.contains("character")||!j["character"].is_number_integer())return false;
 auto l=j["line"].get<long long>(),c=j["character"].get<long long>();
 if(l<0||c<0||l>2147483647LL||c>2147483647LL)return false;
 p={static_cast<int>(l),static_cast<int>(c)};return true;
}
bool Range(const nlohmann::json& j,CodeGraphRange& r){
 return j.is_object()&&j.contains("start")&&j.contains("end")&&Position(j["start"],r.start)&&Position(j["end"],r.end)
 &&(r.start.line<r.end.line||(r.start.line==r.end.line&&r.start.character<=r.end.character));
}
bool CallRanges(const nlohmann::json& ranges){
 if(!ranges.is_array())return false;
 for(const auto& value:ranges){CodeGraphRange range;if(!Range(value,range))return false;}
 return true;
}
std::string SymbolId(const CodeGraphNode& n){
 std::ostringstream s;s<<n.uri<<'#'<<n.selectionRange.start.line<<':'<<n.selectionRange.start.character<<'-'<<n.selectionRange.end.line<<':'<<n.selectionRange.end.character<<':'<<n.symbolKind<<':'<<n.name;return s.str();
}
}
bool CodeGraphDataModel::ReadSymbol(const nlohmann::json& j,CodeGraphNode& n){
 if(!j.is_object()||!j.contains("name")||!j["name"].is_string()||j["name"].get<std::string>().empty()
 ||!j.contains("kind")||!j["kind"].is_number_integer()||!j.contains("uri")||!j["uri"].is_string()||j["uri"].get<std::string>().empty()
 ||!j.contains("range")||!j.contains("selectionRange")||!Range(j["range"],n.range)||!Range(j["selectionRange"],n.selectionRange)){
  m_error="Invalid LSP CallHierarchyItem: expected name, kind, URI and valid source ranges.";return false;
 }
 auto k=j["kind"].get<long long>();if(k<1||k>26){m_error="LSP SymbolKind is outside the valid range.";return false;}
 const auto& a=n.selectionRange;const auto& b=n.range;
 if(a.start.line<b.start.line||a.end.line>b.end.line||(a.start.line==b.start.line&&a.start.character<b.start.character)||(a.end.line==b.end.line&&a.end.character>b.end.character)){
  m_error="CallHierarchyItem selectionRange must be contained in range.";return false;
 }
 n.name=j["name"].get<std::string>();n.symbolKind=static_cast<int>(k);n.uri=j["uri"].get<std::string>();n.id=SymbolId(n);return true;
}
bool CodeGraphDataModel::AddSymbol(const nlohmann::json& j,std::string* id){
 CodeGraphNode n;if(!ReadSymbol(j,n))return false;auto key=n.id;m_nodes.insert_or_assign(key,std::move(n));if(id)*id=key;m_error.clear();return true;
}
bool CodeGraphDataModel::AddEdge(const CodeGraphNode& from,const CodeGraphNode& to,const nlohmann::json& ranges){
 if(!CallRanges(ranges)){m_error="Call relationship contains an invalid fromRanges array or source range.";return false;}
 auto id=from.id+" -> "+to.id;auto [it,inserted]=m_edges.try_emplace(id,CodeGraphEdge{id,from.id,to.id,{}});(void)inserted;
 for(const auto& j:ranges){CodeGraphRange r;(void)Range(j,r);if(std::find(it->second.callSites.begin(),it->second.callSites.end(),r)==it->second.callSites.end())it->second.callSites.push_back(r);}
 m_error.clear();return true;
}
bool CodeGraphDataModel::AddIncomingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage){
 CodeGraphNode target;if(!ReadSymbol(selected,target))return false;if(!calls.is_array()){m_error="Incoming call results must be an array.";return false;}
 std::vector<std::pair<CodeGraphNode,const nlohmann::json*>> parsed;parsed.reserve(calls.size());
 for(const auto& j:calls){
  if(!j.is_object()||!j.contains("from")||!j.contains("fromRanges")){m_error="Incoming call result is missing its caller or fromRanges.";return false;}
  CodeGraphNode caller;if(!ReadSymbol(j["from"],caller))return false;
  if(!CallRanges(j["fromRanges"])){m_error="Incoming call result contains invalid source ranges.";return false;}
  parsed.emplace_back(std::move(caller),&j["fromRanges"]);
 }
 m_nodes.insert_or_assign(target.id,target);
 for(const auto& entry:parsed){if(!AddEdge(entry.first,target,*entry.second))return false;m_nodes.insert_or_assign(entry.first.id,entry.first);}
 m_incomingCoverage=coverage;m_error.clear();return true;
}
bool CodeGraphDataModel::AddOutgoingCalls(const nlohmann::json& selected,const nlohmann::json& calls,CodeGraphCoverage coverage){
 CodeGraphNode source;if(!ReadSymbol(selected,source))return false;if(!calls.is_array()){m_error="Outgoing call results must be an array.";return false;}
 std::vector<std::pair<CodeGraphNode,const nlohmann::json*>> parsed;parsed.reserve(calls.size());
 for(const auto& j:calls){
  if(!j.is_object()||!j.contains("to")||!j.contains("fromRanges")){m_error="Outgoing call result is missing its callee or fromRanges.";return false;}
  CodeGraphNode callee;if(!ReadSymbol(j["to"],callee))return false;
  if(!CallRanges(j["fromRanges"])){m_error="Outgoing call result contains invalid source ranges.";return false;}
  parsed.emplace_back(std::move(callee),&j["fromRanges"]);
 }
 m_nodes.insert_or_assign(source.id,source);
 for(const auto& entry:parsed){if(!AddEdge(source,entry.first,*entry.second))return false;m_nodes.insert_or_assign(entry.first.id,entry.first);}
 m_outgoingCoverage=coverage;m_error.clear();return true;
}
bool CodeGraphDataModel::AddDefinitionLocations(const nlohmann::json& selected,const nlohmann::json& locations,CodeGraphCoverage coverage){
 CodeGraphNode symbol;if(!ReadSymbol(selected,symbol))return false;
 if(!locations.is_array()){m_error="Definition results must be an array.";return false;}
 std::vector<CodeGraphDefinitionLocation> parsed;parsed.reserve(locations.size());
 for(const auto& value:locations){
  if(!value.is_object()){m_error="Definition result must be a Location or LocationLink object.";return false;}
  CodeGraphDefinitionLocation location;location.symbolId=symbol.id;
  const bool link=value.contains("targetUri");
  const char* uriKey=link?"targetUri":"uri";
  const char* rangeKey=link?"targetRange":"range";
  if(!value.contains(uriKey)||!value[uriKey].is_string()||value[uriKey].get<std::string>().empty()
   ||!value.contains(rangeKey)||!Range(value[rangeKey],location.range)){
   m_error="Definition result is missing a valid target URI or range.";return false;
  }
  location.uri=value[uriKey].get<std::string>();
  if(link){
   if(!value.contains("targetSelectionRange")||!Range(value["targetSelectionRange"],location.selectionRange)){
    m_error="Definition LocationLink is missing a valid targetSelectionRange.";return false;
   }
  }else location.selectionRange=location.range;
  const auto& a=location.selectionRange;const auto& b=location.range;
  if(a.start.line<b.start.line||a.end.line>b.end.line
   ||(a.start.line==b.start.line&&a.start.character<b.start.character)
   ||(a.end.line==b.end.line&&a.end.character>b.end.character)){
   m_error="Definition selectionRange must be contained in its target range.";return false;
  }
  std::ostringstream id;id<<symbol.id<<" => "<<location.uri<<'#'<<a.start.line<<':'<<a.start.character<<'-'<<a.end.line<<':'<<a.end.character;
  location.id=id.str();parsed.push_back(std::move(location));
 }
 m_nodes.insert_or_assign(symbol.id,symbol);
 for(auto it=m_definitions.begin();it!=m_definitions.end();){
  if(it->second.symbolId==symbol.id)it=m_definitions.erase(it);else ++it;
 }
 for(auto& location:parsed)m_definitions.insert_or_assign(location.id,std::move(location));
 m_definitionCoverage=coverage;m_definitionCoverageBySymbol[symbol.id]=coverage;m_error.clear();return true;
}
void CodeGraphDataModel::Clear() noexcept{m_nodes.clear();m_edges.clear();m_definitions.clear();m_definitionCoverageBySymbol.clear();m_incomingCoverage=CodeGraphCoverage::Unqueried;m_outgoingCoverage=CodeGraphCoverage::Unqueried;m_definitionCoverage=CodeGraphCoverage::Unqueried;m_error.clear();}
}
