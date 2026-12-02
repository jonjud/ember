#include "Editor/EditorScriptSourcePanel.hpp"

#include <imgui.h>

#include <cstdio>

namespace ember
{
namespace
{
ImVec4 ToScriptSourceColor(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}
}

void EditorScriptSourcePanel::Draw(EditorContext& context,
    bool& isOpen,
    bool& isDirty,
    bool& allowClose,
    std::string& assetId,
    std::string& originalSource,
    std::filesystem::path& sourcePath,
    std::array<char, 65536>& sourceBuffer,
    EditorScriptValidationState& validation,
    const std::function<void()>& saveSource,
    const std::function<void()>& validateSource,
    const std::function<void()>& reloadSource)
{
    if (!isOpen) return;
    bool keepOpen = true;
    if (ImGui::Begin("Script Source Editor", &keepOpen))
    {
        if (assetId.empty())
        {
            ImGui::TextDisabled("Choose a Script asset in Asset Browser and open it here.");
        }
        else
        {
            ImGui::Text("%s%s", assetId.c_str(), isDirty ? " *" : "");
            ImGui::SameLine();
            ImGui::TextDisabled("%s", sourcePath.generic_string().c_str());
            ImGui::BeginDisabled(!isDirty || context.isPlaying);
            if (ImGui::Button("Save"))
                saveSource();
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(context.isPlaying);
            if (ImGui::Button("Validate"))
                validateSource();
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(isDirty);
            if (ImGui::Button("Reload from Disk"))
                reloadSource();
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::TextDisabled("Text source only | 64 KiB max");
            if (ImGui::InputTextMultiline("##ScriptSource",
                sourceBuffer.data(), sourceBuffer.size(),
                ImVec2(-1.0F, 420.0F), ImGuiInputTextFlags_AllowTabInput))
            {
                isDirty = true;
                validation.Clear();
            }
            if (validation.hasResult)
            {
                if (validation.succeeded)
                {
                    ImGui::TextColored(ToScriptSourceColor(context.themePalette.success),
                        "Syntax valid — Lua source parsed successfully.");
                }
                else
                {
                    ImGui::TextColored(ToScriptSourceColor(context.themePalette.error),
                        "Syntax error at line %zu, column %zu",
                        validation.line, validation.column);
                    ImGui::TextWrapped("%s", validation.message.c_str());
                }
            }
            if (isDirty)
            {
                ImGui::TextColored(ToScriptSourceColor(context.themePalette.warning),
                    "Unsaved changes — save before opening another Script asset.");
                if (ImGui::Button("Discard Changes"))
                {
                    isDirty = false;
                    validation.Clear();
                    sourceBuffer.fill('\0');
                    originalSource.clear();
                    assetId.clear();
                    sourcePath.clear();
                    allowClose = true;
                    keepOpen = false;
                }
            }
            if (context.isPlaying)
                ImGui::TextDisabled("Stop Play Mode to edit or save source files.");
        }
    }
    ImGui::End();
    if (!keepOpen)
    {
        if (isDirty && !allowClose)
        {
            isOpen = true;
            SetEditorStatusMessage(context.statusMessage,
                "Unsaved Script changes kept open; save or discard them explicitly");
        }
        else
        {
            isOpen = false;
        }
        allowClose = false;
    }
}

} // namespace ember
