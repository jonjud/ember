#pragma once
#include "Editor/LspMessageCodec.hpp"
#include "Editor/LspProcess.hpp"
#include <chrono>
#include <filesystem>
#include <map>
#include <set>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
namespace ember {
class ClangdSession {
public:
 enum class State { Stopped, Starting, Ready, Failed };
 enum class IndexingState { Unknown, Indexing, Complete };
 ClangdSession()=default;~ClangdSession()=default;
 ClangdSession(const ClangdSession&)=delete;ClangdSession& operator=(const ClangdSession&)=delete;
 [[nodiscard]] bool Start(const std::filesystem::path& executable,const std::filesystem::path& projectRoot,const std::filesystem::path& compilationDatabasePath,const std::vector<std::string>& extraArguments = {});
 [[nodiscard]] bool Pump();void Stop() noexcept;
 [[nodiscard]] State GetState()const noexcept{return m_state;}
 [[nodiscard]] bool HasDiagnostics()const noexcept{return m_hasDiagnostics;}
 [[nodiscard]] IndexingState GetIndexingState()const noexcept{return m_indexingState;}
 [[nodiscard]] int GetIndexingPercentage()const noexcept{return m_indexingPercentage;}
 [[nodiscard]] const std::string& GetIndexingMessage()const noexcept{return m_indexingMessage;}
 [[nodiscard]] const nlohmann::json& GetDiagnostics()const noexcept{return m_diagnostics;}
 [[nodiscard]] const std::filesystem::path& GetTranslationUnit()const noexcept{return m_translationUnit;}
 [[nodiscard]] const std::string& GetDocumentUri()const noexcept{return m_documentUri;}
 [[nodiscard]] const std::string& GetError()const noexcept{return m_error;}
 [[nodiscard]] bool SupportsCallHierarchy()const noexcept{return m_supportsCallHierarchy;}
 [[nodiscard]] bool SupportsDefinition()const noexcept{return m_supportsDefinition;}
 [[nodiscard]] bool SupportsTypeHierarchy()const noexcept{return m_supportsTypeHierarchy;}
 [[nodiscard]] bool SupportsDocumentLinks()const noexcept{return m_supportsDocumentLinks;}
 [[nodiscard]] bool RequestDocumentLinks(const std::filesystem::path& path);
 void CancelDocumentLinksRequest() noexcept;
 [[nodiscard]] bool RequestCallHierarchy(int line,int character);
 [[nodiscard]] bool RequestIncomingCalls(const nlohmann::json& item);
 [[nodiscard]] bool RequestOutgoingCalls(const nlohmann::json& item);
 [[nodiscard]] bool RequestDefinition(const nlohmann::json& item);
 [[nodiscard]] bool RequestTypeHierarchy(int line,int character);
 [[nodiscard]] bool RequestTypeHierarchy(const std::string& uri,int line,int character);
 [[nodiscard]] bool RequestSupertypes(const nlohmann::json& item);
 [[nodiscard]] bool RequestSubtypes(const nlohmann::json& item);
 [[nodiscard]] bool OpenDocument(const std::filesystem::path& path);
 [[nodiscard]] bool IsCallHierarchyComplete()const noexcept{return m_callHierarchyComplete;}
 [[nodiscard]] bool AreIncomingCallsComplete()const noexcept{return m_incomingCallsComplete;}
 [[nodiscard]] bool AreOutgoingCallsComplete()const noexcept{return m_outgoingCallsComplete;}
 [[nodiscard]] bool IsDefinitionComplete()const noexcept{return m_definitionComplete;}
 [[nodiscard]] bool IsTypeHierarchyComplete()const noexcept{return m_typeHierarchyComplete;}
 [[nodiscard]] bool AreSupertypesComplete()const noexcept{return m_supertypesComplete;}
 [[nodiscard]] bool AreSubtypesComplete()const noexcept{return m_subtypesComplete;}
 [[nodiscard]] bool AreDocumentLinksComplete()const noexcept{return m_documentLinksComplete;}
 [[nodiscard]] const nlohmann::json& GetCallHierarchyItems()const noexcept{return m_callHierarchyItems;}
 [[nodiscard]] const nlohmann::json& GetIncomingCalls()const noexcept{return m_incomingCalls;}
 [[nodiscard]] const nlohmann::json& GetOutgoingCalls()const noexcept{return m_outgoingCalls;}
 [[nodiscard]] const nlohmann::json& GetDefinitions()const noexcept{return m_definitions;}
 [[nodiscard]] const nlohmann::json& GetTypeHierarchyItems()const noexcept{return m_typeHierarchyItems;}
 [[nodiscard]] const nlohmann::json& GetSupertypes()const noexcept{return m_supertypes;}
 [[nodiscard]] const nlohmann::json& GetSubtypes()const noexcept{return m_subtypes;}
 [[nodiscard]] const nlohmann::json& GetDocumentLinks()const noexcept{return m_documentLinks;}
 [[nodiscard]] const std::string& GetCallHierarchyError()const noexcept{return m_callHierarchyError;}
 [[nodiscard]] const std::string& GetIncomingCallsError()const noexcept{return m_incomingCallsError;}
 [[nodiscard]] const std::string& GetOutgoingCallsError()const noexcept{return m_outgoingCallsError;}
 [[nodiscard]] const std::string& GetDefinitionError()const noexcept{return m_definitionError;}
 [[nodiscard]] const std::string& GetTypeHierarchyError()const noexcept{return m_typeHierarchyError;}
 [[nodiscard]] const std::string& GetSupertypesError()const noexcept{return m_supertypesError;}
 [[nodiscard]] const std::string& GetSubtypesError()const noexcept{return m_subtypesError;}
 [[nodiscard]] const std::string& GetDocumentLinksError()const noexcept{return m_documentLinksError;}
 [[nodiscard]] const std::string& GetDocumentLinksUri()const noexcept{return m_documentLinksUri;}
private:
 enum class RequestKind { PrepareCallHierarchy, IncomingCalls, OutgoingCalls, Definition, PrepareTypeHierarchy, Supertypes, Subtypes, DocumentLinks };
 struct PendingRequest { RequestKind kind; std::chrono::steady_clock::time_point deadline; };
 static constexpr std::chrono::seconds RequestTimeout{5};
 static constexpr std::chrono::seconds DocumentLinkRequestTimeout{15};
 void FailPendingRequests(const std::string& reason);
 [[nodiscard]] bool Send(const nlohmann::json& message);
 [[nodiscard]] bool SendNotification(const std::string& method,nlohmann::json params);
 [[nodiscard]] bool OpenFirstTranslationUnit();
 [[nodiscard]] bool OpenDocumentInternal(const std::filesystem::path& path);
 [[nodiscard]] bool SendCallHierarchyRequest(RequestKind kind,const std::string& method,nlohmann::json params);
 void HandleResponse(const nlohmann::json& message);
 LspProcess m_process;LspMessageCodec m_codec;State m_state=State::Stopped;
 std::filesystem::path m_translationUnit;std::string m_documentUri,m_error;std::set<std::string> m_openDocuments;
 nlohmann::json m_diagnostics=nlohmann::json::array();int m_nextRequestId=1;bool m_hasDiagnostics=false;
 bool m_supportsCallHierarchy=false,m_supportsDefinition=false,m_supportsTypeHierarchy=false,m_supportsDocumentLinks=false,m_callHierarchyComplete=false,m_incomingCallsComplete=false,m_outgoingCallsComplete=false,m_definitionComplete=false;
 bool m_typeHierarchyComplete=false,m_supertypesComplete=false,m_subtypesComplete=false,m_documentLinksComplete=false;
 IndexingState m_indexingState=IndexingState::Unknown; int m_indexingPercentage=0; std::string m_indexingMessage,m_indexingProgressToken;
 nlohmann::json m_callHierarchyItems=nlohmann::json::array(),m_incomingCalls=nlohmann::json::array(),m_outgoingCalls=nlohmann::json::array(),m_definitions=nlohmann::json::array();
 nlohmann::json m_typeHierarchyItems=nlohmann::json::array(),m_supertypes=nlohmann::json::array(),m_subtypes=nlohmann::json::array(),m_documentLinks=nlohmann::json::array();
 std::string m_callHierarchyError,m_incomingCallsError,m_outgoingCallsError,m_definitionError;
 std::string m_typeHierarchyError,m_supertypesError,m_subtypesError,m_documentLinksError,m_documentLinksUri;int m_documentLinksRequestId=0;std::map<int,PendingRequest> m_pendingRequests;
};
} // namespace ember
