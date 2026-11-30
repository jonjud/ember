#include "Editor/LspProcess.hpp"

#include <chrono>
#include <thread>
#include <utility>

#ifdef _WIN32
#define NOMINMAX
#include <Windows.h>
#else
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace ember
{
namespace
{
#ifdef _WIN32
std::wstring Utf8ToWide(const std::string& value)
{
    if (value.empty()) return {};
    const int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
        value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (count <= 0) return {};
    std::wstring result(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(),
        static_cast<int>(value.size()), result.data(), count) != count)
        return {};
    return result;
}

std::wstring QuoteArgument(const std::wstring& value)
{
    std::wstring result = L"\"";
    std::size_t backslashes = 0;
    for (wchar_t character : value)
    {
        if (character == L'\\') { ++backslashes; continue; }
        if (character == L'\"')
        {
            result.append(backslashes * 2U + 1U, L'\\');
            result.push_back(character);
            backslashes = 0;
            continue;
        }
        result.append(backslashes, L'\\');
        backslashes = 0;
        result.push_back(character);
    }
    result.append(backslashes * 2U, L'\\');
    result.push_back(L'\"');
    return result;
}
#endif
} // namespace

LspProcess::~LspProcess() { Stop(); }

void LspProcess::SetError(std::string message)
{
    if (m_error.empty()) m_error = std::move(message);
}

bool LspProcess::Start(const std::filesystem::path& executable,
    const std::vector<std::string>& arguments,
    const std::filesystem::path& workingDirectory)
{
    Stop();
    m_error.clear();
    if (executable.empty())
    {
        SetError("clangd executable path is empty.");
        return false;
    }

#ifdef _WIN32
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE childInput = nullptr;
    HANDLE parentInput = nullptr;
    HANDLE parentOutput = nullptr;
    HANDLE childOutput = nullptr;
    if (!CreatePipe(&childInput, &parentInput, &security, 0) ||
        !CreatePipe(&parentOutput, &childOutput, &security, 0))
    {
        if (childInput) CloseHandle(childInput);
        if (parentInput) CloseHandle(parentInput);
        if (parentOutput) CloseHandle(parentOutput);
        if (childOutput) CloseHandle(childOutput);
        SetError("Could not create clangd stdio pipes.");
        return false;
    }
    SetHandleInformation(parentInput, HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(parentOutput, HANDLE_FLAG_INHERIT, 0);

    const std::wstring executableWide = executable.wstring();
    std::wstring commandLine = QuoteArgument(executableWide);
    for (const auto& argument : arguments)
    {
        const std::wstring wide = Utf8ToWide(argument);
        if (!argument.empty() && wide.empty())
        {
            CloseHandle(childInput); CloseHandle(parentInput);
            CloseHandle(parentOutput); CloseHandle(childOutput);
            SetError("A clangd argument is not valid UTF-8.");
            return false;
        }
        commandLine.push_back(L' ');
        commandLine += QuoteArgument(wide);
    }
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = childInput;
    startup.hStdOutput = childOutput;
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    const std::wstring directory = workingDirectory.empty()
        ? std::wstring{} : workingDirectory.wstring();
    const BOOL created = CreateProcessW(executableWide.c_str(), commandLine.data(),
        nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr,
        directory.empty() ? nullptr : directory.c_str(), &startup, &process);
    CloseHandle(childInput);
    CloseHandle(childOutput);
    if (!created)
    {
        CloseHandle(parentInput); CloseHandle(parentOutput);
        SetError("Could not start clangd (Windows error " +
            std::to_string(GetLastError()) + ").");
        return false;
    }
    CloseHandle(process.hThread);
    m_process = process.hProcess;
    m_stdin = parentInput;
    m_stdout = parentOutput;
#else
    int inputPipe[2]{-1, -1};
    int outputPipe[2]{-1, -1};
    if (pipe(inputPipe) != 0 || pipe(outputPipe) != 0)
    {
        if (inputPipe[0] >= 0) close(inputPipe[0]);
        if (inputPipe[1] >= 0) close(inputPipe[1]);
        if (outputPipe[0] >= 0) close(outputPipe[0]);
        if (outputPipe[1] >= 0) close(outputPipe[1]);
        SetError("Could not create clangd stdio pipes.");
        return false;
    }
    const pid_t child = fork();
    if (child < 0)
    {
        close(inputPipe[0]); close(inputPipe[1]);
        close(outputPipe[0]); close(outputPipe[1]);
        SetError("Could not fork clangd process.");
        return false;
    }
    if (child == 0)
    {
        (void)dup2(inputPipe[0], STDIN_FILENO);
        (void)dup2(outputPipe[1], STDOUT_FILENO);
        close(inputPipe[0]); close(inputPipe[1]);
        close(outputPipe[0]); close(outputPipe[1]);
        if (!workingDirectory.empty() && chdir(workingDirectory.c_str()) != 0)
            _exit(126);
        std::vector<std::string> storage;
        storage.reserve(arguments.size() + 1U);
        storage.push_back(executable.string());
        storage.insert(storage.end(), arguments.begin(), arguments.end());
        std::vector<char*> argv;
        argv.reserve(storage.size() + 1U);
        for (auto& item : storage) argv.push_back(item.data());
        argv.push_back(nullptr);
        execvp(argv[0], argv.data());
        _exit(127);
    }
    close(inputPipe[0]);
    close(outputPipe[1]);
    const int flags = fcntl(outputPipe[0], F_GETFL, 0);
    if (flags >= 0) (void)fcntl(outputPipe[0], F_SETFL, flags | O_NONBLOCK);
    m_process = static_cast<int>(child);
    m_stdin = inputPipe[1];
    m_stdout = outputPipe[0];
#endif
    return true;
}

bool LspProcess::Write(std::string_view bytes)
{
    if (bytes.empty()) return true;
#ifdef _WIN32
    if (!m_stdin) { SetError("clangd stdin is not available."); return false; }
    std::size_t offset = 0;
    while (offset < bytes.size())
    {
        const DWORD chunk = static_cast<DWORD>((bytes.size() - offset) > 0x7fffffffU
            ? 0x7fffffffU : bytes.size() - offset);
        DWORD written = 0;
        if (!WriteFile(static_cast<HANDLE>(m_stdin), bytes.data() + offset,
            chunk, &written, nullptr) || written == 0)
        {
            SetError("Could not write to clangd stdin.");
            return false;
        }
        offset += written;
    }
#else
    if (m_stdin < 0) { SetError("clangd stdin is not available."); return false; }
    std::size_t offset = 0;
    while (offset < bytes.size())
    {
        const ssize_t written = write(m_stdin, bytes.data() + offset, bytes.size() - offset);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) { SetError("Could not write to clangd stdin."); return false; }
        offset += static_cast<std::size_t>(written);
    }
#endif
    return true;
}

bool LspProcess::ReadAvailable(std::string& bytes)
{
    bytes.clear();
#ifdef _WIN32
    if (!m_stdout) return true;
    DWORD available = 0;
    if (!PeekNamedPipe(static_cast<HANDLE>(m_stdout), nullptr, 0, nullptr, &available, nullptr))
    {
        if (GetLastError() == ERROR_BROKEN_PIPE) return true;
        SetError("Could not inspect clangd stdout.");
        return false;
    }
    if (available == 0) return true;
    bytes.resize(available);
    DWORD received = 0;
    if (!ReadFile(static_cast<HANDLE>(m_stdout), bytes.data(), available, &received, nullptr))
    {
        bytes.clear();
        SetError("Could not read clangd stdout.");
        return false;
    }
    bytes.resize(received);
#else
    if (m_stdout < 0) return true;
    char buffer[16U * 1024U];
    for (;;)
    {
        const ssize_t received = read(m_stdout, buffer, sizeof(buffer));
        if (received > 0) { bytes.append(buffer, static_cast<std::size_t>(received)); continue; }
        if (received == 0) break;
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
        SetError("Could not read clangd stdout.");
        return false;
    }
#endif
    return true;
}

bool LspProcess::IsRunning() const noexcept
{
#ifdef _WIN32
    return m_process && WaitForSingleObject(static_cast<HANDLE>(m_process), 0) == WAIT_TIMEOUT;
#else
    if (m_process < 0) return false;
    int status = 0;
    const pid_t result = waitpid(static_cast<pid_t>(m_process), &status, WNOHANG);
    return result == 0;
#endif
}

void LspProcess::Stop() noexcept
{
#ifdef _WIN32
    if (m_stdin) { CloseHandle(static_cast<HANDLE>(m_stdin)); m_stdin = nullptr; }
    if (m_process)
    {
        HANDLE process = static_cast<HANDLE>(m_process);
        if (WaitForSingleObject(process, 500) == WAIT_TIMEOUT)
        {
            (void)TerminateProcess(process, 1);
            (void)WaitForSingleObject(process, 1000);
        }
        CloseHandle(process);
        m_process = nullptr;
    }
    if (m_stdout) { CloseHandle(static_cast<HANDLE>(m_stdout)); m_stdout = nullptr; }
#else
    if (m_stdin >= 0) { close(m_stdin); m_stdin = -1; }
    if (m_process >= 0)
    {
        const pid_t child = static_cast<pid_t>(m_process);
        int status = 0;
        bool exited = false;
        for (int attempt = 0; attempt < 50; ++attempt)
        {
            const pid_t result = waitpid(child, &status, WNOHANG);
            if (result == child || (result < 0 && errno == ECHILD)) { exited = true; break; }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (!exited)
        {
            (void)kill(child, SIGTERM);
            for (int attempt = 0; attempt < 50; ++attempt)
            {
                const pid_t result = waitpid(child, &status, WNOHANG);
                if (result == child || (result < 0 && errno == ECHILD)) { exited = true; break; }
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
        if (!exited) { (void)kill(child, SIGKILL); (void)waitpid(child, &status, 0); }
        m_process = -1;
    }
    if (m_stdout >= 0) { close(m_stdout); m_stdout = -1; }
#endif
}
} // namespace ember
