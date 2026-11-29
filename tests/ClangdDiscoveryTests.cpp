#include "Editor/ClangdDiscovery.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#ifndef _WIN32
#include <sys/stat.h>
#endif

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (condition) std::cout << "[PASS] " << message << '\\n';
    else { std::cerr << "[FAIL] " << message << '\\n'; ++failures; }
}

bool MakeExecutable(const std::filesystem::path& path)
{
    std::ofstream output(path, std::ios::binary);
    output << "fixture";
    output.close();
#ifndef _WIN32
    std::error_code error;
    std::filesystem::permissions(path,
        std::filesystem::perms::owner_read |
        std::filesystem::perms::owner_write |
        std::filesystem::perms::owner_exec,
        std::filesystem::perm_options::replace, error);
    return !error;
#else
    return true;
#endif
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember-clangd-discovery-tests";
    std::error_code error;
    std::filesystem::remove_all(root, error);
    const auto overrideDir = root / "override";
    const auto pathDir = root / "path-entry";
    std::filesystem::create_directories(overrideDir);
    std::filesystem::create_directories(pathDir);
#ifdef _WIN32
    const auto binaryName = "clangd.exe";
#else
    const auto binaryName = "clangd";
#endif
    const auto overrideBinary = overrideDir / binaryName;
    const auto pathBinary = pathDir / binaryName;
    Check(MakeExecutable(overrideBinary) && MakeExecutable(pathBinary),
        "creates isolated executable fixtures");

    const auto explicitResult = ember::ClangdDiscovery::Find(
        overrideBinary.string(), pathDir.string());
    Check(explicitResult && *explicitResult == std::filesystem::absolute(overrideBinary).lexically_normal(),
        "explicit executable override takes priority");

    const auto directoryResult = ember::ClangdDiscovery::Find(
        overrideDir.string(), pathDir.string());
    Check(directoryResult && *directoryResult == std::filesystem::absolute(overrideBinary).lexically_normal(),
        "explicit directory resolves the clangd executable");

    const auto pathResult = ember::ClangdDiscovery::Find("", pathDir.string());
    Check(pathResult && *pathResult == std::filesystem::absolute(pathBinary).lexically_normal(),
        "searches PATH directories when no override is supplied");

    const auto missing = ember::ClangdDiscovery::Find(
        (root / "missing").string(), (root / "empty").string());
    Check(!missing, "returns unavailable when no clangd executable exists");

    std::filesystem::remove_all(root, error);
    return failures == 0 ? 0 : 1;
}
