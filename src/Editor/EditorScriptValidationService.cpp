#include "Editor/EditorScriptValidationService.hpp"
#include "Engine/Scripting/LuaScriptRuntime.hpp"
namespace ember
{
EditorScriptValidationState EditorScriptValidationService::Validate(
    std::string_view source, const std::string& sourceName)
{
    EditorScriptValidationState result;
    result.hasResult = true;
    result.succeeded = LuaScriptRuntime::ValidateSource(
        source, sourceName, &result.message, &result.line, &result.column);
    if (result.succeeded)
    {
        result.line = 0;
        result.column = 0;
    }
    return result;
}
} // namespace ember
