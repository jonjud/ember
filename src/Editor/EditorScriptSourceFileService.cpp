#include "Editor/EditorScriptSourceFileService.hpp"

#include "Engine/Core/FileSystem.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <system_error>
#include <vector>

namespace ember
{
namespace
{
void SetError(std::string* error, const char* message)
{
    if (error != nullptr) *error = message;
}

std::optional<std::string> ReadBoundedTextFile(
    const std::filesystem::path& path, std::string* error)
{
    std::error_code filesystemError;
    const auto size = std::filesystem::file_size(path, filesystemError);
    if (filesystemError)
    {
        SetError(error, "Could not determine Script source file size.");
        return std::nullopt;
    }
    if (size > EditorScriptSourceFileService::MaxSourceBytes)
    {
        SetError(error, "Script source exceeds the 64 KiB Editor limit.");
        return std::nullopt;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input)
    {
        SetError(error, "Could not open Script source.");
        return std::nullopt;
    }

    std::string contents(static_cast<std::size_t>(size), '\0');
    if (size != 0)
    {
        input.read(contents.data(), static_cast<std::streamsize>(size));
        if (input.gcount() != static_cast<std::streamsize>(size) || input.bad())
        {
            SetError(error, "Could not read complete Script source.");
            return std::nullopt;
        }
    }

    if (input.peek() != std::char_traits<char>::eof())
    {
        SetError(error, "Script source changed while it was being read.");
        return std::nullopt;
    }
    if (contents.find('\0') != std::string::npos)
    {
        SetError(error, "Script source contains a NUL byte and cannot be opened as text.");
        return std::nullopt;
    }

    if (error != nullptr) error->clear();
    return contents;
}
}

std::optional<std::string> EditorScriptSourceFileService::Read(
    const std::filesystem::path& path, std::string* error)
{
    if (path.empty())
    {
        SetError(error, "Script source path is empty.");
        return std::nullopt;
    }
    return ReadBoundedTextFile(path, error);
}

bool EditorScriptSourceFileService::SaveIfUnchanged(
    const std::filesystem::path& path, std::string_view original,
    std::string_view edited, std::string* error)
{
    if (path.empty())
    {
        SetError(error, "Script source path is empty.");
        return false;
    }
    if (edited.size() > MaxSourceBytes)
    {
        SetError(error, "Edited Script source exceeds the 64 KiB Editor limit.");
        return false;
    }
    if (edited.find('\0') != std::string_view::npos)
    {
        SetError(error, "Edited Script source contains a NUL byte.");
        return false;
    }

    const auto current = ReadBoundedTextFile(path, error);
    if (!current) return false;
    if (*current != original)
    {
        SetError(error, "Script source changed on disk; reload before saving.");
        return false;
    }

    if (!WriteFileAtomically(path, edited, false, error)) return false;
    if (error != nullptr) error->clear();
    return true;
}
} // namespace ember
