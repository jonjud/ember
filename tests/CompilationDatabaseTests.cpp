#include "Editor/CompilationDatabase.hpp"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\\n';
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "ember_compilation_database_tests";
    std::error_code ignored;
    std::filesystem::remove_all(root, ignored);
    std::filesystem::create_directories(root / "build");
    const auto databasePath = root / "build" / "compile_commands.json";
    const auto absoluteDirectory = (root / "absolute-project").lexically_normal();
    const auto absoluteSource = (absoluteDirectory / "src" / "scene.cpp").lexically_normal();

    {
        nlohmann::json entries = nlohmann::json::array();
        entries.push_back({
            {"directory", "../project"},
            {"file", "src/main.cpp"},
            {"arguments", {"clang++", "-Iinclude", "-c", "src/main.cpp"}},
            {"output", "main.o"}
        });
        entries.push_back({
            {"directory", absoluteDirectory.generic_string()},
            {"file", absoluteSource.generic_string()},
            {"command", "clang++ -c scene.cpp"}
        });
        std::ofstream database(databasePath);
        database << entries.dump(2);
    }

    ember::CompilationDatabase database;
    Check(database.Load(databasePath), "loads a standard compilation database");
    Check(database.GetCommands().size() == 2, "retains every translation-unit command");
    if (database.GetCommands().size() == 2)
    {
        const auto& first = database.GetCommands()[0];
        Check(first.directory == (root / "project").lexically_normal(),
            "resolves a relative working directory against the database location");
        Check(first.file == (root / "project" / "src" / "main.cpp").lexically_normal(),
            "resolves a relative source file against its working directory");
        Check(first.arguments.size() == 4 && first.arguments[1] == "-Iinclude",
            "preserves compiler arguments without shell tokenization");
        Check(first.output == "main.o", "retains optional compiler output metadata");
        const auto& second = database.GetCommands()[1];
        Check(second.directory == absoluteDirectory,
            "preserves absolute working directories");
        Check(second.file == absoluteSource,
            "preserves absolute source paths");
        Check(second.command == "clang++ -c scene.cpp",
            "preserves the command form when arguments are unavailable");
    }

    {
        std::ofstream invalid(databasePath);
        invalid << R"([{"directory":".","file":"broken.cpp"}])";
    }
    Check(!database.Load(databasePath), "rejects entries without command or arguments");
    Check(database.GetCommands().empty(), "does not retain stale entries after a failed load");
    Check(!database.GetError().empty(), "reports a useful validation error");

    {
        std::ofstream invalid(databasePath);
        invalid << R"({"not":"an array"})";
    }
    Check(!database.Load(databasePath), "rejects a non-array compilation database");

    {
        std::ofstream invalid(databasePath);
        invalid << R"([{"directory":".","file":"a.cpp","arguments":["clang++",7]}])";
    }
    Check(!database.Load(databasePath), "rejects non-string compiler arguments");

    std::filesystem::remove_all(root, ignored);
    return failures == 0 ? 0 : 1;
}
