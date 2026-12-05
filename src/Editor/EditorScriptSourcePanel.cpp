#include "Editor/EditorScriptSourcePanel.hpp"
#include "Editor/QuietIntelligenceModel.hpp"

#include <imgui.h>

#include <cstdio>
#include <string>
#include <utility>

namespace ember
{
namespace
{
ImVec4 ToScriptSourceColor(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}

int CaptureScriptCaret(ImGuiInputTextCallbackData* data)
{
    if (data == nullptr || data->UserData == nullptr || data->Buf == nullptr)
        return 0;

    auto* caret = static_cast<std::pair<int*, int*>*>(data->UserData);
    if (caret->first == nullptr || caret->second == nullptr)
        return 0;

    const int cursor = data->CursorPos < 0
        ? 0 : (data->CursorPos > data->BufTextLen ? data->BufTextLen : data->CursorPos);
    int line = 0;
    int column = 0;
    for (int i = 0; i < cursor; ++i)
    {
        if (data->Buf[i] == '\n')
        {
            ++line;
            column = 0;
        }
        else if (data->Buf[i] != '\r')
        {
            ++column;
        }
    }
    *caret->first = line;
    *caret->second = column;
    return 0;
}
} // namespace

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
    if (!isOpen)
    {
        m_lastDocumentPath.clear();
        return;
    }
    const std::string currentDocumentPath = sourcePath.generic_string();
    if (currentDocumentPath != m_lastDocumentPath)
    {
        m_lastDocumentPath = currentDocumentPath;
        m_caretLine = 0;
        m_caretColumn = 0;
    }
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
            std::pair<int*, int*> caretPointers{&m_caretLine, &m_caretColumn};
            if (ImGui::InputTextMultiline("##ScriptSource",
                sourceBuffer.data(), sourceBuffer.size(),
                ImVec2(-1.0F, 420.0F),
                ImGuiInputTextFlags_AllowTabInput | ImGuiInputTextFlags_CallbackAlways,
                CaptureScriptCaret, &caretPointers))
            {
                isDirty = true;
                validation.Clear();
            }
            ImGui::TextDisabled("Caret: line %d, column %d",
                m_caretLine + 1, m_caretColumn + 1);

            QuietIntelligenceDocumentContext intelligenceContext;
            intelligenceContext.documentPath = sourcePath.generic_string();
            intelligenceContext.caretLine = m_caretLine;
            intelligenceContext.caretColumn = m_caretColumn;
            intelligenceContext.isScript = !assetId.empty();
            intelligenceContext.isDirty = isDirty;
            intelligenceContext.hasCurrentValidation = validation.hasResult;
            intelligenceContext.dismissedSuggestionIds = m_dismissedIntelligenceSuggestionIds;
            const auto suggestions = QuietIntelligenceModel::EvaluateDocument(intelligenceContext);
            if (!suggestions.empty())
            {
                ImGui::Separator();
                ImGui::Text("Quiet Intelligence");
                for (const auto& suggestion : suggestions)
                {
                    ImGui::PushID(suggestion.id.c_str());
                    ImGui::TextWrapped("%s", suggestion.title.c_str());
                    ImGui::TextWrapped("%s", suggestion.explanation.c_str());
                    ImGui::TextDisabled("%s:%d:%d",
                        suggestion.evidence.sourceUri.c_str(),
                        suggestion.evidence.sourceRange.start.line + 1,
                        suggestion.evidence.sourceRange.start.character + 1);
                    if (ImGui::Button("Validate now"))
                        validateSource();
                    ImGui::SameLine();
                    if (ImGui::SmallButton("Dismiss"))
                        m_dismissedIntelligenceSuggestionIds.push_back(suggestion.id);
                    ImGui::PopID();
                }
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
                    m_caretLine = 0;
                    m_caretColumn = 0;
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
