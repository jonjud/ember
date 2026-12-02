#include "Editor/EditorScriptValidationService.hpp"
#include <iostream>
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
    const auto valid = ember::EditorScriptValidationService::Validate(
        "local answer = 42\nprint(answer)\n", "valid.lua");
    Check(valid.hasResult && valid.succeeded, "Valid Lua source succeeds");
    Check(valid.line == 0 && valid.column == 0, "Successful validation clears coordinates");
    const auto invalid = ember::EditorScriptValidationService::Validate(
        "local = 42\n", "invalid.lua");
    Check(invalid.hasResult && !invalid.succeeded, "Invalid Lua source fails");
    Check(!invalid.message.empty(), "Invalid Lua source includes a diagnostic");
    Check(invalid.line > 0, "Invalid Lua source reports a line number");
    auto state = invalid;
    state.Clear();
    Check(!state.hasResult && !state.succeeded && state.message.empty() &&
        state.line == 0 && state.column == 0, "Clear resets the complete validation state");
    if (failures != 0) return 1;
    std::cout << "All Script validation service tests passed.\n";
    return 0;
}
