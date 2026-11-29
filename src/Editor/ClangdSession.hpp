#pragma once
#include "Editor/LspMessageCodec.hpp"
#include "Editor/LspProcess.hpp"
#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
namespace ember {
class ClangdSession {
public:
 enum class State { Stopped, Starting, Ready, Failed };
 ClangdSession()=default;~ClangdSession()=default;
 ClangdSession(const ClangdSession&)=delete;ClangdSession& operator=(const ClangdSession&)=delete;
 [[nodiscard]] bool Start(const std::filesystem::path& executable,const std::filesystem::path& projectRoot,const std::filesystem::path& compilationDatabasePath,
     const std::vector<std::string>& extraArguments = {});
 [[nodiscard]] bool Pump();void Stop() noexcept;
 [[nodiscard]] State GetState()const noexcept{return m_state;}
 [[nodiscard]] bool HasDiagnostics()const noexcept{return m_hasDiagnostics;}
 [[nodiscard]] const nlohmann::json& GetDiagnostics()const noexcept{return m_diagnostics;}
 [[nodiscard]] const std::filesystem::path& GetTranslationUnit()const noexcept{return m_translationUnit;}
 [[nodiscard]] const std::string& GetError()const noexcept{return m_error;}
private:
 [[nodiscard]] bool Send(const nlohmann::json& message);
 [[nodiscard]] bool SendNotification(const std::string& method,nlohmann::json params);
 [[nodiscard]] bool OpenFirstTranslationUnit();
 LspProcess m_process;LspMessageCodec m_codec;State m_state=State::Stopped;
 std::filesystem::path m_translationUnit;std::string m_documentUri,m_error;
 nlohmann::json m_diagnostics=nlohmann::json::array();int m_nextRequestId=1;bool m_hasDiagnostics=false;
};
} // namespace ember
