#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace ember
{
// Small optional child-process wrapper for Editor tooling. stdout/stdin are
// private pipes; stderr remains attached to the parent for useful diagnostics.
class LspProcess
{
public:
    LspProcess() = default;
    ~LspProcess();
    LspProcess(const LspProcess&) = delete;
    LspProcess& operator=(const LspProcess&) = delete;

    [[nodiscard]] bool Start(const std::filesystem::path& executable,
        const std::vector<std::string>& arguments = {},
        const std::filesystem::path& workingDirectory = {});
    [[nodiscard]] bool Write(std::string_view bytes);
    [[nodiscard]] bool ReadAvailable(std::string& bytes);
    [[nodiscard]] bool IsRunning() const noexcept;
    void Stop() noexcept;
    [[nodiscard]] const std::string& GetError() const noexcept { return m_error; }

private:
    void SetError(std::string message);

    std::string m_error;
#ifdef _WIN32
    void* m_process = nullptr;
    void* m_stdin = nullptr;
    void* m_stdout = nullptr;
#else
    int m_process = -1;
    int m_stdin = -1;
    int m_stdout = -1;
#endif
};
} // namespace ember
