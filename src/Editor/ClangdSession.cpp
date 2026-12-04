#include "Editor/ClangdSession.hpp"
#include "Editor/CompilationDatabase.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>
namespace ember {
namespace {
std::string PathUtf8(const std::filesystem::path& p){const auto v=p.u8string();return std::string(reinterpret_cast<const char*>(v.data()),v.size());}
std::string FileUri(const std::filesystem::path& p){
 std::string v=PathUtf8(std::filesystem::absolute(p).lexically_normal());
#ifdef _WIN32
 std::replace(v.begin(),v.end(),'\\','/');
 if(!v.empty()&&v.front()!='/')v.insert(v.begin(),'/');
#endif
 constexpr char h[]="0123456789ABCDEF";std::string out="file://";
 for(unsigned char c:v){bool safe=(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~'||c=='/'||c==':';if(safe)out.push_back(static_cast<char>(c));else{out.push_back('%');out.push_back(h[c>>4U]);out.push_back(h[c&15U]);}}
 return out;
}
bool ReadSource(const std::filesystem::path& p,std::string& out,std::string& error){
 std::error_code ec;auto n=std::filesystem::file_size(p,ec);if(ec||n>LspMessageCodec::MaxBodyBytes/2U){error="Translation unit is unavailable or exceeds the LSP document size limit.";return false;}
 std::ifstream f(p,std::ios::binary);if(!f){error="Could not read translation unit: "+PathUtf8(p);return false;}
 out.assign(std::istreambuf_iterator<char>(f),{});if(!f.eof()&&f.fail()){error="Could not finish reading translation unit.";return false;}return true;
}
bool IsValidDocumentLink(const nlohmann::json& link){
 if(!link.is_object()||!link.contains("range")||!link["range"].is_object())return false;
 const auto& range=link["range"];
 for(const char* key:{"start","end"}){
  const auto position=range.find(key);
  if(position==range.end()||!position->is_object()||!position->contains("line")||!(*position)["line"].is_number_integer()
   ||!position->contains("character")||!(*position)["character"].is_number_integer()
   ||(*position)["line"].get<long long>()<0||(*position)["character"].get<long long>()<0)return false;
 }
 const auto target=link.find("target");
 return target==link.end()||(target->is_string()&&!target->get<std::string>().empty());
}
}
bool ClangdSession::Start(const std::filesystem::path& exe,const std::filesystem::path& root,const std::filesystem::path& dbPath,const std::vector<std::string>& extraArguments){
 Stop();m_error.clear();m_codec.Reset();m_diagnostics=nlohmann::json::array();m_hasDiagnostics=false;m_nextRequestId=1;
 m_supportsCallHierarchy=false;m_supportsDefinition=false;m_supportsTypeHierarchy=false;m_supportsDocumentLinks=false;m_callHierarchyComplete=false;m_incomingCallsComplete=false;m_outgoingCallsComplete=false;m_definitionComplete=false;
 m_typeHierarchyComplete=false;m_supertypesComplete=false;m_subtypesComplete=false;m_documentLinksComplete=false;
 m_indexingState=IndexingState::Unknown;m_indexingPercentage=0;m_indexingMessage.clear();m_indexingProgressToken.clear();
 m_callHierarchyItems=nlohmann::json::array();m_incomingCalls=nlohmann::json::array();m_outgoingCalls=nlohmann::json::array();m_definitions=nlohmann::json::array();m_typeHierarchyItems=nlohmann::json::array();m_supertypes=nlohmann::json::array();m_subtypes=nlohmann::json::array();m_documentLinks=nlohmann::json::array();m_documentLinksError.clear();m_documentLinksUri.clear();m_callHierarchyError.clear();m_incomingCallsError.clear();m_outgoingCallsError.clear();m_definitionError.clear();m_typeHierarchyError.clear();m_supertypesError.clear();m_subtypesError.clear();m_documentLinksError.clear();m_pendingRequests.clear();
 CompilationDatabase db;if(!db.Load(dbPath)){m_error=db.GetError();m_state=State::Failed;return false;}
 m_translationUnit=db.GetCommands().front().file;std::string source;if(!ReadSource(m_translationUnit,source,m_error)){m_state=State::Failed;return false;}
 auto dbDir=std::filesystem::absolute(dbPath.parent_path()).lexically_normal();auto project=std::filesystem::absolute(root).lexically_normal();
 std::vector<std::string> arguments{"--compile-commands-dir="+PathUtf8(dbDir),"--background-index"};arguments.insert(arguments.end(),extraArguments.begin(),extraArguments.end());
 if(!m_process.Start(exe,arguments,project)){m_error=m_process.GetError();m_state=State::Failed;return false;}
 m_documentUri=FileUri(m_translationUnit);m_openDocuments.clear();
 nlohmann::json init={{"jsonrpc","2.0"},{"id",m_nextRequestId++},{"method","initialize"},{"params",{{"processId",nullptr},{"rootUri",FileUri(project)},{"clientInfo",{{"name","EMBER Editor"},{"version","0.1.0"}}},{"capabilities",{{"window",{{"workDoneProgress",true},{"implicitWorkDoneProgressCreate",true}}},{"workspace",{{"configuration",true},{"workspaceFolders",true}}},{"textDocument",{{"publishDiagnostics",{{"relatedInformation",true}}},{"callHierarchy",{{"dynamicRegistration",false}}},{"typeHierarchy",{{"dynamicRegistration",false}}}}}}}}}};
 if(!Send(init)){m_state=State::Failed;m_process.Stop();return false;}m_state=State::Starting;return true;
}
bool ClangdSession::Send(const nlohmann::json& m){std::string frame;if(!LspMessageCodec::Encode(m,frame,&m_error))return false;if(!m_process.Write(frame)){m_error=m_process.GetError();return false;}return true;}
bool ClangdSession::SendNotification(const std::string& method,nlohmann::json params){return Send({{"jsonrpc","2.0"},{"method",method},{"params",std::move(params)}});}
bool ClangdSession::OpenDocumentInternal(const std::filesystem::path& path){
 const auto uri=FileUri(path);if(m_openDocuments.contains(uri))return true;
 std::string source;if(!ReadSource(path,source,m_error))return false;
 if(!SendNotification("textDocument/didOpen",{{"textDocument",{{"uri",uri},{"languageId","cpp"},{"version",1},{"text",std::move(source)}}}}))return false;
 m_openDocuments.insert(uri);return true;
}
bool ClangdSession::OpenFirstTranslationUnit(){return OpenDocumentInternal(m_translationUnit);}
bool ClangdSession::OpenDocument(const std::filesystem::path& path){
 if(m_state!=State::Ready){m_error="Cannot open a source document before clangd is ready.";return false;}
 return OpenDocumentInternal(path);
}
bool ClangdSession::SendCallHierarchyRequest(RequestKind kind,const std::string& method,nlohmann::json params){
 if(m_state!=State::Ready||!m_supportsCallHierarchy){m_callHierarchyError="clangd call hierarchy is not available in the current session.";return false;}
 const int id=m_nextRequestId++;if(!Send({{"jsonrpc","2.0"},{"id",id},{"method",method},{"params",std::move(params)}}))return false;
 m_pendingRequests.emplace(id,PendingRequest{kind,std::chrono::steady_clock::now()+RequestTimeout});return true;
}
bool ClangdSession::RequestCallHierarchy(int line,int character){
 if(line<0||character<0){m_callHierarchyError="Call hierarchy position must be non-negative.";return false;}
 m_callHierarchyItems=nlohmann::json::array();m_callHierarchyComplete=false;m_callHierarchyError.clear();
 return SendCallHierarchyRequest(RequestKind::PrepareCallHierarchy,"textDocument/prepareCallHierarchy",{{"textDocument",{{"uri",m_documentUri}}},{"position",{{"line",line},{"character",character}}}});
}
bool ClangdSession::RequestIncomingCalls(const nlohmann::json& item){
 if(!item.is_object()||!item.contains("uri")||!item["uri"].is_string()||!item.contains("range")||!item.contains("selectionRange")){m_callHierarchyError="Incoming call query requires a valid CallHierarchyItem.";return false;}
 m_incomingCalls=nlohmann::json::array();m_incomingCallsComplete=false;m_incomingCallsError.clear();m_callHierarchyError.clear();
 const bool sent=SendCallHierarchyRequest(RequestKind::IncomingCalls,"callHierarchy/incomingCalls",{{"item",item}});
 if(!sent)m_incomingCallsError=m_callHierarchyError;
 return sent;
}
bool ClangdSession::RequestOutgoingCalls(const nlohmann::json& item){
 if(!item.is_object()||!item.contains("uri")||!item["uri"].is_string()||!item.contains("range")||!item.contains("selectionRange")){m_callHierarchyError="Outgoing call query requires a valid CallHierarchyItem.";return false;}
 m_outgoingCalls=nlohmann::json::array();m_outgoingCallsComplete=false;m_outgoingCallsError.clear();m_callHierarchyError.clear();
 const bool sent=SendCallHierarchyRequest(RequestKind::OutgoingCalls,"callHierarchy/outgoingCalls",{{"item",item}});
 if(!sent)m_outgoingCallsError=m_callHierarchyError;
 return sent;
}
bool ClangdSession::RequestDefinition(const nlohmann::json& item){
 m_definitions=nlohmann::json::array();m_definitionComplete=false;m_definitionError.clear();
 if(m_state!=State::Ready||!m_supportsDefinition){m_definitionError="clangd definition requests are not available in the current session.";return false;}
 if(!item.is_object()||!item.contains("uri")||!item["uri"].is_string()||item["uri"].get<std::string>().empty()
  ||!item.contains("selectionRange")||!item["selectionRange"].is_object()
  ||!item["selectionRange"].contains("start")||!item["selectionRange"]["start"].is_object()
  ||!item["selectionRange"]["start"].contains("line")||!item["selectionRange"]["start"]["line"].is_number_integer()
  ||!item["selectionRange"]["start"].contains("character")||!item["selectionRange"]["start"]["character"].is_number_integer()){
  m_definitionError="Definition query requires a symbol URI and valid selectionRange start position.";return false;
 }
 const auto& start=item["selectionRange"]["start"];
 const auto line=start["line"].get<long long>(),character=start["character"].get<long long>();
 if(line<0||character<0||line>2147483647LL||character>2147483647LL){m_definitionError="Definition query position must be non-negative and in range.";return false;}
 const int id=m_nextRequestId++;
 if(!Send({{"jsonrpc","2.0"},{"id",id},{"method","textDocument/definition"},{"params",{{"textDocument",{{"uri",item["uri"]}}},{"position",{{"line",line},{"character",character}}}}}})){
  m_definitionError=m_error;return false;
 }
 m_pendingRequests.emplace(id,PendingRequest{RequestKind::Definition,std::chrono::steady_clock::now()+RequestTimeout});
 return true;
}

bool ClangdSession::RequestDocumentLinks(const std::filesystem::path& path){
 if(std::any_of(m_pendingRequests.begin(),m_pendingRequests.end(),[](const auto& entry){return entry.second.kind==RequestKind::DocumentLinks;})){
  m_documentLinksError="A document-link request is already pending.";
  return false;
 }
 m_documentLinks=nlohmann::json::array();m_documentLinksComplete=false;m_documentLinksError.clear();m_documentLinksUri.clear();
 if(m_state!=State::Ready||!m_supportsDocumentLinks){m_documentLinksError="clangd document links are not available in the current session.";return false;}
 if(path.empty()){m_documentLinksError="Document-link query requires a file path.";return false;}
 const auto absolutePath=std::filesystem::absolute(path).lexically_normal();
 if(!OpenDocumentInternal(absolutePath)){m_documentLinksError=m_error;return false;}
 m_documentLinksUri=FileUri(absolutePath);
 const int id=m_nextRequestId++;
 if(!Send({{"jsonrpc","2.0"},{"id",id},{"method","textDocument/documentLink"},{"params",{{"textDocument",{{"uri",m_documentLinksUri}}}}}})){
  m_documentLinksError=m_error;return false;
 }
 m_pendingRequests.emplace(id,PendingRequest{RequestKind::DocumentLinks,std::chrono::steady_clock::now()+DocumentLinkRequestTimeout});
 m_documentLinksRequestId=id;
 return true;
}
void ClangdSession::CancelDocumentLinksRequest() noexcept{
 if(m_documentLinksRequestId==0)return;
 const int id=m_documentLinksRequestId;
 (void)SendNotification("$/cancelRequest",{{"id",id}});
 m_pendingRequests.erase(id);
 m_documentLinksRequestId=0;
 m_documentLinksError="Document-link request was cancelled.";
 m_documentLinksComplete=true;
}
bool ClangdSession::RequestTypeHierarchy(int line,int character){return RequestTypeHierarchy(m_documentUri,line,character);}
bool ClangdSession::RequestTypeHierarchy(const std::string& uri,int line,int character){
 m_typeHierarchyItems=nlohmann::json::array();m_typeHierarchyComplete=false;m_typeHierarchyError.clear();
 if(m_state!=State::Ready||!m_supportsTypeHierarchy){m_typeHierarchyError="clangd type hierarchy is not available in the current session.";return false;}
 if(uri.empty()||line<0||character<0){m_typeHierarchyError="Type hierarchy query requires a URI and non-negative source position.";return false;}
 const int id=m_nextRequestId++;
 if(!Send({{"jsonrpc","2.0"},{"id",id},{"method","textDocument/prepareTypeHierarchy"},{"params",{{"textDocument",{{"uri",uri}}},{"position",{{"line",line},{"character",character}}}}}})){
  m_typeHierarchyError=m_error;return false;
 }
 m_pendingRequests.emplace(id,PendingRequest{RequestKind::PrepareTypeHierarchy,std::chrono::steady_clock::now()+RequestTimeout});
 return true;
}
bool ClangdSession::RequestSupertypes(const nlohmann::json& item){
 m_supertypes=nlohmann::json::array();m_supertypesComplete=false;m_supertypesError.clear();
 if(m_state!=State::Ready||!m_supportsTypeHierarchy){m_supertypesError="clangd type hierarchy is not available in the current session.";return false;}
 if(!item.is_object()||!item.contains("uri")||!item["uri"].is_string()||!item.contains("range")||!item.contains("selectionRange")){
  m_supertypesError="Supertype query requires a valid TypeHierarchyItem.";return false;
 }
 const int id=m_nextRequestId++;
 if(!Send({{"jsonrpc","2.0"},{"id",id},{"method","typeHierarchy/supertypes"},{"params",{{"item",item}}}})){
  m_supertypesError=m_error;return false;
 }
 m_pendingRequests.emplace(id,PendingRequest{RequestKind::Supertypes,std::chrono::steady_clock::now()+RequestTimeout});
 return true;
}
bool ClangdSession::RequestSubtypes(const nlohmann::json& item){
 m_subtypes=nlohmann::json::array();m_subtypesComplete=false;m_subtypesError.clear();
 if(m_state!=State::Ready||!m_supportsTypeHierarchy){m_subtypesError="clangd type hierarchy is not available in the current session.";return false;}
 if(!item.is_object()||!item.contains("uri")||!item["uri"].is_string()||!item.contains("range")||!item.contains("selectionRange")){
  m_subtypesError="Subtype query requires a valid TypeHierarchyItem.";return false;
 }
 const int id=m_nextRequestId++;
 if(!Send({{"jsonrpc","2.0"},{"id",id},{"method","typeHierarchy/subtypes"},{"params",{{"item",item}}}})){
  m_subtypesError=m_error;return false;
 }
 m_pendingRequests.emplace(id,PendingRequest{RequestKind::Subtypes,std::chrono::steady_clock::now()+RequestTimeout});
 return true;
}
void ClangdSession::HandleResponse(const nlohmann::json& msg){
 if(!msg.contains("id")||!msg["id"].is_number_integer())return;
 const int id=msg["id"].get<int>();
 if(id==1&&m_state==State::Starting){
  if(msg.contains("error")||!msg.contains("result")){m_error="clangd rejected the LSP initialize request.";m_state=State::Failed;return;}
  const auto caps=msg["result"].value("capabilities",nlohmann::json::object());
  const auto provider=caps.find("callHierarchyProvider");
  m_supportsCallHierarchy=provider!=caps.end()&&((provider->is_boolean()&&provider->get<bool>())||provider->is_object());
  const auto definitionProvider=caps.find("definitionProvider");
  m_supportsDefinition=definitionProvider!=caps.end()&&((definitionProvider->is_boolean()&&definitionProvider->get<bool>())||definitionProvider->is_object());
  const auto typeHierarchyProvider=caps.find("typeHierarchyProvider");
  m_supportsTypeHierarchy=typeHierarchyProvider!=caps.end()&&((typeHierarchyProvider->is_boolean()&&typeHierarchyProvider->get<bool>())||typeHierarchyProvider->is_object());
  const auto documentLinkProvider=caps.find("documentLinkProvider");
  m_supportsDocumentLinks=documentLinkProvider!=caps.end()&&((documentLinkProvider->is_boolean()&&documentLinkProvider->get<bool>())||documentLinkProvider->is_object());
  if(!SendNotification("initialized",nlohmann::json::object())||!OpenFirstTranslationUnit()){m_state=State::Failed;return;}
  m_state=State::Ready;return;
 }
 const auto pending=m_pendingRequests.find(id);if(pending==m_pendingRequests.end())return;
 const RequestKind kind=pending->second.kind;m_pendingRequests.erase(pending);
 const bool failed=msg.contains("error");
 const nlohmann::json result=(!failed&&msg.contains("result"))?msg["result"]:nlohmann::json(nullptr);
 const std::string responseError=failed?"clangd semantic request failed: "+msg["error"].dump():std::string{};
 switch(kind){
 case RequestKind::PrepareCallHierarchy:
  m_callHierarchyError=responseError;
  m_callHierarchyItems=result.is_array()?result:(result.is_object()?nlohmann::json::array({result}):nlohmann::json::array());m_callHierarchyComplete=true;break;
 case RequestKind::IncomingCalls:
  m_incomingCallsError=responseError;
  m_incomingCalls=result.is_array()?result:nlohmann::json::array();m_incomingCallsComplete=true;break;
 case RequestKind::OutgoingCalls:
  m_outgoingCallsError=responseError;
  m_outgoingCalls=result.is_array()?result:nlohmann::json::array();m_outgoingCallsComplete=true;break;
 case RequestKind::Definition:
  m_definitionError=responseError;
  m_definitions=result.is_array()?result:(result.is_object()?nlohmann::json::array({result}):nlohmann::json::array());m_definitionComplete=true;break;
 case RequestKind::PrepareTypeHierarchy:
  m_typeHierarchyError=responseError;m_typeHierarchyItems=result.is_array()?result:(result.is_object()?nlohmann::json::array({result}):nlohmann::json::array());m_typeHierarchyComplete=true;break;
 case RequestKind::Supertypes:
  m_supertypesError=responseError;m_supertypes=result.is_array()?result:nlohmann::json::array();m_supertypesComplete=true;break;
 case RequestKind::Subtypes:
  m_subtypesError=responseError;m_subtypes=result.is_array()?result:nlohmann::json::array();m_subtypesComplete=true;break;
 case RequestKind::DocumentLinks:
  m_documentLinksError=responseError;
  m_documentLinks=nlohmann::json::array();
  if(!failed&&msg.contains("result")&&!result.is_null()&&!result.is_array())
   m_documentLinksError="clangd document-link response was not an array.";
  else if(result.is_array()){
   for(const auto& link:result){
    if(!IsValidDocumentLink(link)){
     m_documentLinksError="clangd returned a malformed document-link item.";
     m_documentLinks=nlohmann::json::array();
     break;
    }
    m_documentLinks.push_back(link);
   }
  }
  m_documentLinksComplete=true;m_documentLinksRequestId=0;break;
 }
}
void ClangdSession::FailPendingRequests(const std::string& reason){
 for(const auto& [id,pending]:m_pendingRequests){
  (void)id;
  switch(pending.kind){
  case RequestKind::PrepareCallHierarchy:m_callHierarchyError=reason;m_callHierarchyComplete=true;break;
  case RequestKind::IncomingCalls:m_incomingCallsError=reason;m_incomingCallsComplete=true;break;
  case RequestKind::OutgoingCalls:m_outgoingCallsError=reason;m_outgoingCallsComplete=true;break;
  case RequestKind::Definition:m_definitionError=reason;m_definitionComplete=true;break;
  case RequestKind::PrepareTypeHierarchy:m_typeHierarchyError=reason;m_typeHierarchyComplete=true;break;
  case RequestKind::Supertypes:m_supertypesError=reason;m_supertypesComplete=true;break;
  case RequestKind::Subtypes:m_subtypesError=reason;m_subtypesComplete=true;break;
  case RequestKind::DocumentLinks:m_documentLinksError=reason;m_documentLinksComplete=true;m_documentLinksRequestId=0;break;
  }
 }
 m_pendingRequests.clear();
}
bool ClangdSession::Pump(){
 if(m_state==State::Stopped||m_state==State::Failed)return false;
 if(!m_process.IsRunning()){
  m_error="clangd process exited unexpectedly.";
  FailPendingRequests(m_error);
  m_state=State::Failed;
  return false;
 }
 std::string bytes;if(!m_process.ReadAvailable(bytes)){m_error=m_process.GetError();FailPendingRequests(m_error);m_state=State::Failed;return false;}
 auto messages=m_codec.Feed(bytes);if(m_codec.HasError()){m_error=m_codec.GetError();FailPendingRequests(m_error);m_state=State::Failed;return false;}
 for(const auto& msg:messages){
  if(msg.contains("id")&&!msg.contains("method")){HandleResponse(msg);if(m_state==State::Failed)return false;continue;}
  if(msg.value("method",std::string{})=="$/progress"){
   const auto params=msg.find("params");
   if(params!=msg.end()&&params->is_object()&&params->contains("token")&&!m_indexingProgressToken.empty()&&(*params)["token"]==m_indexingProgressToken){
    const auto value=params->find("value");
    if(value!=params->end()&&value->is_object()){
     const std::string kind=value->value("kind",std::string{});
     if(kind=="begin"){m_indexingState=IndexingState::Indexing;m_indexingPercentage=0;m_indexingMessage=value->value("title",std::string{"Indexing"});}
     else if(kind=="report"){m_indexingState=IndexingState::Indexing;if(value->contains("percentage")&&(*value)["percentage"].is_number())m_indexingPercentage=std::clamp(static_cast<int>((*value)["percentage"].get<double>()),0,100);if(value->contains("message")&&(*value)["message"].is_string())m_indexingMessage=(*value)["message"].get<std::string>();}
     else if(kind=="end"){m_indexingState=IndexingState::Complete;m_indexingPercentage=100;if(value->contains("message")&&(*value)["message"].is_string())m_indexingMessage=(*value)["message"].get<std::string>();}
    }
   }
   continue;
  }
  if(msg.value("method",std::string{})=="textDocument/publishDiagnostics"){
   auto p=msg.find("params");if(p==msg.end()||!p->is_object()||!p->contains("uri")||!(*p)["uri"].is_string()||!p->contains("diagnostics")||!(*p)["diagnostics"].is_array())continue;
   if((*p)["uri"].get<std::string>()==m_documentUri){m_diagnostics=(*p)["diagnostics"];m_hasDiagnostics=true;}continue;
  }
  if(msg.contains("id")&&msg.contains("method")){if(msg["method"]=="window/workDoneProgress/create"){const auto params=msg.find("params");if(params!=msg.end()&&params->is_object()&&params->contains("token"))m_indexingProgressToken=(*params)["token"].is_string()?(*params)["token"].get<std::string>():(*params)["token"].dump();}const nlohmann::json result=msg["method"]=="window/workDoneProgress/create"?nlohmann::json(nullptr):nlohmann::json::array();if(!Send({{"jsonrpc","2.0"},{"id",msg["id"]},{"result",result}})){m_state=State::Failed;return false;}}
 }
 const auto now=std::chrono::steady_clock::now();
 for(auto it=m_pendingRequests.begin();it!=m_pendingRequests.end();){
  if(now<it->second.deadline){++it;continue;}
  const int requestId=it->first;
  const RequestKind kind=it->second.kind;
  it=m_pendingRequests.erase(it);
  const auto timeout = kind == RequestKind::DocumentLinks ? DocumentLinkRequestTimeout : RequestTimeout;
  const std::string reason="clangd request timed out after "+std::to_string(timeout.count())+" seconds.";
  (void)SendNotification("$/cancelRequest",{{"id",requestId}});
  switch(kind){
  case RequestKind::PrepareCallHierarchy:m_callHierarchyError=reason;m_callHierarchyComplete=true;break;
  case RequestKind::IncomingCalls:m_incomingCallsError=reason;m_incomingCallsComplete=true;break;
  case RequestKind::OutgoingCalls:m_outgoingCallsError=reason;m_outgoingCallsComplete=true;break;
  case RequestKind::Definition:m_definitionError=reason;m_definitionComplete=true;break;
  case RequestKind::PrepareTypeHierarchy:m_typeHierarchyError=reason;m_typeHierarchyComplete=true;break;
  case RequestKind::Supertypes:m_supertypesError=reason;m_supertypesComplete=true;break;
  case RequestKind::Subtypes:m_subtypesError=reason;m_subtypesComplete=true;break;
  case RequestKind::DocumentLinks:m_documentLinksError=reason;m_documentLinksComplete=true;break;
  }
 }
 return true;
}
void ClangdSession::Stop() noexcept{
 if(m_process.IsRunning()){
  std::string frame;(void)LspMessageCodec::Encode({{"jsonrpc","2.0"},{"id",m_nextRequestId++},{"method","shutdown"}},frame);if(!frame.empty())(void)m_process.Write(frame);
  std::string exitFrame;(void)LspMessageCodec::Encode({{"jsonrpc","2.0"},{"method","exit"},{"params",nlohmann::json::object()}},exitFrame);if(!exitFrame.empty())(void)m_process.Write(exitFrame);
 }
 m_process.Stop();m_codec.Reset();m_openDocuments.clear();m_state=State::Stopped;m_hasDiagnostics=false;m_diagnostics=nlohmann::json::array();m_documentLinksRequestId=0;m_pendingRequests.clear();
}
} // namespace ember
