#include "Editor/EditorConsolePanel.hpp"

#include <imgui.h>

namespace ember
{
namespace
{
ImVec4 ToConsoleColor(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}
}

void EditorConsolePanel::Draw(EditorContext& context)
{
    if (!m_isOpen) return;

    ImGui::SetNextWindowSize(ImVec2(700.0F, 300.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Console", &m_isOpen))
    {
        if (ImGui::BeginTabBar("EMBERConsoleTabs"))
        {
            if (ImGui::BeginTabItem("Log"))
            {
                const auto entries = context.logger.Snapshot();
                if (ImGui::Button("Clear")) context.logger.Clear();
                ImGui::SameLine();
                ImGui::TextDisabled("%zu / %zu entries", entries.size(), context.logger.Capacity());

                ImGui::SetNextItemWidth(180.0F);
                ImGui::InputTextWithHint("##LogTextFilter", "Filter category or message",
                    m_logTextFilter, sizeof(m_logTextFilter));
                ImGui::SameLine();
                static constexpr const char* levelNames[] = {
                    "All levels", "Trace", "Debug", "Info", "Warning", "Error", "Critical"
                };
                ImGui::SetNextItemWidth(130.0F);
                ImGui::Combo("##LogLevelFilter", &m_logLevelFilter, levelNames,
                    static_cast<int>(std::size(levelNames)));
                ImGui::Separator();

                const std::string filter = m_logTextFilter;
                const EditorThemePalette palette = context.themePalette;
                std::size_t visibleCount = 0;
                if (ImGui::BeginChild("EngineLogEntries", ImVec2(0.0F, 0.0F),
                    ImGuiChildFlags_Borders))
                {
                    for (std::size_t index = 0; index < entries.size(); ++index)
                    {
                        const LogEntry& entry = entries[index];
                        if (m_logLevelFilter != 0 &&
                            static_cast<int>(entry.level) != m_logLevelFilter - 1)
                            continue;
                        if (!filter.empty() &&
                            entry.category.find(filter) == std::string::npos &&
                            entry.message.find(filter) == std::string::npos)
                            continue;

                        ++visibleCount;
                        ImGui::PushID(static_cast<int>(index));
                        ImVec4 color = ToConsoleColor(palette.text);
                        if (entry.level == LogLevel::Warning) color = ToConsoleColor(palette.warning);
                        else if (entry.level == LogLevel::Error || entry.level == LogLevel::Critical)
                            color = ToConsoleColor(palette.error);
                        else if (entry.level == LogLevel::Debug || entry.level == LogLevel::Trace)
                            color = ToConsoleColor(palette.logDebug);
                        ImGui::TextColored(color, "[%llu] [%s] [%s]",
                            static_cast<unsigned long long>(entry.sequence),
                            ToString(entry.level), entry.category.c_str());
                        ImGui::SameLine();
                        ImGui::TextWrapped("%s", entry.message.c_str());
                        ImGui::PopID();
                    }
                    if (visibleCount == 0)
                        ImGui::TextDisabled(entries.empty() ? "No log entries yet."
                            : "No entries match the current filters.");
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Script Diagnostics"))
            {
                if (!context.isPlaying)
                {
                    ImGui::TextDisabled(
                        "Start Play Mode to inspect script runtime diagnostics.");
                }
                else
                {
                    const auto& diagnostics = context.scene.GetScriptDiagnostics();
                    ImGui::Text("Runtime instances: %zu",
                        context.scene.GetScriptInstanceCount());
                    ImGui::SameLine();
                    ImGui::Text("Diagnostics: %zu", diagnostics.size());
                    ImGui::Separator();

                    if (diagnostics.empty())
                    {
                        ImGui::TextDisabled(
                            "No script diagnostics. All active scripts are healthy.");
                    }
                    else
                    {
                        if (ImGui::BeginChild("ScriptDiagnosticList",
                            ImVec2(0.0F, 0.0F), ImGuiChildFlags_Borders))
                        {
                            ImGui::PushStyleColor(ImGuiCol_Text,
                                ToConsoleColor(context.themePalette.scriptDiagnostic));
                            for (std::size_t index = 0; index < diagnostics.size(); ++index)
                            {
                                ImGui::PushID(static_cast<int>(index));
                                ImGui::BulletText("%s", diagnostics[index].c_str());
                                ImGui::PopID();
                            }
                            ImGui::PopStyleColor();
                        }
                        ImGui::EndChild();
                    }
                }
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

} // namespace ember
