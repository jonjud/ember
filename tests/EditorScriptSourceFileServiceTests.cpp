#include "Editor/EditorScriptSourceFileService.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\n';
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember_script_source_service_tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    const auto path = root / "sample.lua";
    std::string error;

    { std::ofstream out(path, std::ios::binary); out << "print('hello')\n"; }
    auto loaded = ember::EditorScriptSourceFileService::Read(path, &error);
    Check(loaded && *loaded == "print('hello')\n", "Script source reads as text");
    Check(loaded && ember::EditorScriptSourceFileService::SaveIfUnchanged(
        path, *loaded, "print('updated')\n", &error), "Unchanged source saves atomically");

    loaded = ember::EditorScriptSourceFileService::Read(path, &error);
    Check(loaded && *loaded == "print('updated')\n", "Saved source can be read back");
    { std::ofstream out(path, std::ios::binary | std::ios::trunc); out << "external edit"; }
    Check(loaded && !ember::EditorScriptSourceFileService::SaveIfUnchanged(
        path, *loaded, "overwrite", &error), "External edits prevent overwriting the file");
    { std::ofstream out(path, std::ios::binary | std::ios::trunc); const char binary[] = {'a', '\\0', 'b'}; out.write(binary, sizeof(binary)); }
    Check(!ember::EditorScriptSourceFileService::Read(path, &error),
        "Binary NUL bytes are rejected");
    { std::ofstream out(path, std::ios::binary | std::ios::trunc); out << std::string(65537, 'x'); }
    Check(!ember::EditorScriptSourceFileService::Read(path, &error),
        "Files larger than 64 KiB are rejected");
    Check(!ember::EditorScriptSourceFileService::Read({}, &error),
        "Empty paths are rejected");

    std::filesystem::remove_all(root, ec);
    if (failures != 0) return 1;
    std::cout << "All Script source file service tests passed.\n";
    return 0;
}
