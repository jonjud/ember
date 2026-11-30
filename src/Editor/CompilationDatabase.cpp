#include "Editor/CompilationDatabase.hpp"

#include <nlohmann/json.hpp>

#include <fstream>
#include <system_error>

namespace ember
{
namespace
{
std::filesystem::path PathFromUtf8(const std::string& value)
{
    std::u8string utf8;
    utf8.reserve(value.size());
    for (const unsigned char character : value)
    {
        utf8.push_back(static_cast<char8_t>(character));
    }
    return std::filesystem::path(utf8);
}
} // namespace

bool CompilationDatabase::Load(const std::filesystem::path& databasePath)
{
    m_commands.clear();
    m_error.clear();

    std::ifstream input(databasePath, std::ios::binary);
    if (!input)
    {
        m_error = "Could not open compilation database: " + databasePath.string();
        return false;
    }

    try
    {
        const auto document = nlohmann::json::parse(input);
        if (!document.is_array())
        {
            m_error = "Compilation database root must be a JSON array.";
            return false;
        }

        const auto databaseDirectory = std::filesystem::absolute(
            databasePath.parent_path().empty() ? std::filesystem::current_path() :
                databasePath.parent_path()).lexically_normal();
        std::vector<CompilationCommand> parsed;
        parsed.reserve(document.size());

        for (std::size_t index = 0; index < document.size(); ++index)
        {
            const auto& entry = document[index];
            if (!entry.is_object() || !entry.contains("directory") ||
                !entry["directory"].is_string() || !entry.contains("file") ||
                !entry["file"].is_string())
            {
                m_error = "Compilation database entry " + std::to_string(index) +
                    " must contain string directory and file fields.";
                return false;
            }

            const std::filesystem::path rawDirectory =
                PathFromUtf8(entry["directory"].get<std::string>());
            const std::filesystem::path rawFile =
                PathFromUtf8(entry["file"].get<std::string>());
            if (rawDirectory.empty() || rawFile.empty())
            {
                m_error = "Compilation database entry " + std::to_string(index) +
                    " contains an empty directory or file path.";
                return false;
            }

            CompilationCommand command;
            command.directory = (rawDirectory.is_absolute()
                ? rawDirectory : databaseDirectory / rawDirectory).lexically_normal();
            command.file = (rawFile.is_absolute()
                ? rawFile : command.directory / rawFile).lexically_normal();

            if (entry.contains("command"))
            {
                if (!entry["command"].is_string())
                {
                    m_error = "Compilation database command must be a string.";
                    return false;
                }
                command.command = entry["command"].get<std::string>();
            }
            if (entry.contains("arguments"))
            {
                if (!entry["arguments"].is_array() || entry["arguments"].empty())
                {
                    m_error = "Compilation database arguments must be a non-empty array.";
                    return false;
                }
                for (const auto& argument : entry["arguments"])
                {
                    if (!argument.is_string())
                    {
                        m_error = "Compilation database arguments must contain only strings.";
                        return false;
                    }
                    command.arguments.push_back(argument.get<std::string>());
                }
            }
            if (command.command.empty() && command.arguments.empty())
            {
                m_error = "Compilation database entry " + std::to_string(index) +
                    " must contain command or arguments.";
                return false;
            }
            if (entry.contains("output"))
            {
                if (!entry["output"].is_string())
                {
                    m_error = "Compilation database output must be a string.";
                    return false;
                }
                command.output = entry["output"].get<std::string>();
            }
            parsed.push_back(std::move(command));
        }

        if (parsed.empty())
        {
            m_error = "Compilation database contains no translation units.";
            return false;
        }
        m_commands = std::move(parsed);
        return true;
    }
    catch (const std::exception& exception)
    {
        m_error = std::string("Could not parse compilation database: ") + exception.what();
        return false;
    }
}
} // namespace ember
