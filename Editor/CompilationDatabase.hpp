#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ember
{
struct CompilationCommand
{
    std::filesystem::path directory;
    std::filesystem::path file;
    std::string command;
    std::vector<std::string> arguments;
    std::string output;
};

// Loads the standard Clang compilation database format. This is compilation
// metadata only: it does not claim semantic symbol or call relationships.
class CompilationDatabase
{
public:
    [[nodiscard]] bool Load(const std::filesystem::path& databasePath);
    [[nodiscard]] const std::vector<CompilationCommand>& GetCommands() const noexcept
    {
        return m_commands;
    }
    [[nodiscard]] const std::string& GetError() const noexcept { return m_error; }

private:
    std::vector<CompilationCommand> m_commands;
    std::string m_error;
};
} // namespace ember
