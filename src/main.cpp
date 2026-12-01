#include "Editor/EditorApplication.hpp"
#include "Engine/Core/FileSystem.hpp"

#include <filesystem>
#include <memory>

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
{
    const std::filesystem::path projectFile = argc > 1
        ? std::filesystem::path(argv[1]) : std::filesystem::path{};
#else
int main(int argc, char** argv)
{
    const std::filesystem::path projectFile = argc > 1
        ? ember::PathFromUtf8(argv[1]) : std::filesystem::path{};
#endif
    auto application = std::make_unique<ember::EditorApplication>();
    if (!application->Initialize(projectFile))
        return 1;

    application->Run();
    return 0;
}
