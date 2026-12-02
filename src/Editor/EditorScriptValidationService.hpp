#pragma once
#include <cstddef>
#include <string>
#include <string_view>
namespace ember
{
struct EditorScriptValidationState
{
    bool hasResult = false;
    bool succeeded = false;
    std::string message;
    std::size_t line = 0;
    std::size_t column = 0;
    void Clear()
    {
        hasResult = false;
        succeeded = false;
        message.clear();
        line = 0;
        column = 0;
    }
};
class EditorScriptValidationService
{
public:
    [[nodiscard]] static EditorScriptValidationState Validate(
        std::string_view source, const std::string& sourceName);
};
} // namespace ember
