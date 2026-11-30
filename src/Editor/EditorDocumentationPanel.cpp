#include "Editor/EditorDocumentationPanel.hpp"

#include "Editor/KnowledgeHub.hpp"
#include "Editor/MarkdownRenderer.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <cstdio>
#include <string>
#include <utility>

namespace ember
{
namespace
{
ImVec4 ToDocumentationColor(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}
}

void EditorDocumentationPanel::Draw(EditorContext& context, bool& isOpen,
    KnowledgeHub& knowledgeHub, MarkdownRenderer& markdownRenderer,
    std::array<char, 128>& search, std::size_t& selectedPage,
    std::string& content, std::string& error, SDL_Renderer* renderer)
{
    if (!isOpen) return;
    struct NavigationSection { const char* id; const char* label; };
    static constexpr NavigationSection sections[] = {
        {"getting-started", "Getting Started"}, {"tutorials", "Tutorials"},
        {"feature-guides", "Feature Guides"}, {"api-reference", "API Reference / Technical Reference"},
        {"troubleshooting", "Troubleshooting"}, {"release-notes", "Release Notes"},
        {"example-projects", "Example Projects"}, {"verification", "Verification Checklists"}
    };
    ImGui::SetNextWindowSize(ImVec2(1000.0F, 680.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("EMBER Documentation Center", &isOpen))
    {
        ImGui::TextDisabled("Offline documentation · Installed EMBER %s · Docs EMBER %s",
            knowledgeHub.GetInstalledEngineVersion().empty() ? "unknown" : knowledgeHub.GetInstalledEngineVersion().c_str(),
            knowledgeHub.GetEngineVersion().empty() ? "version unavailable" : knowledgeHub.GetEngineVersion().c_str());
        if (!knowledgeHub.GetVersionWarning().empty())
        {
            ImGui::PushStyleColor(ImGuiCol_Text, ToDocumentationColor(context.themePalette.warning));
            ImGui::TextWrapped("%s", knowledgeHub.GetVersionWarning().c_str());
            ImGui::PopStyleColor();
        }
        ImGui::SetNextItemWidth(-1.0F);
        ImGui::InputTextWithHint("##DocumentationSearch", "Search guides, features, categories and tags...",
            search.data(), search.size());
        ImGui::Separator();
        if (!error.empty()) ImGui::TextWrapped("Documentation error: %s", error.c_str());
        else if (knowledgeHub.GetPages().empty()) ImGui::TextWrapped("Documentation is unavailable. Ensure the documentation folder is beside the Editor executable.");
        else
        {
            const auto matches = knowledgeHub.Search(search.data());
            ImGui::BeginChild("DocumentationNavigation", ImVec2(290.0F, 0.0F), ImGuiChildFlags_Borders);
            ImGui::TextDisabled("%zu matching pages", matches.size());
            ImGui::Separator();
            for (const NavigationSection& section : sections)
            {
                std::size_t count = 0;
                for (const auto index : matches) if (knowledgeHub.GetPages()[index].section == section.id) ++count;
                ImGui::PushID(section.id);
                char label[128]{};
                std::snprintf(label, sizeof(label), "%s (%zu)", section.label, count);
                if (ImGui::TreeNodeEx(section.id, ImGuiTreeNodeFlags_DefaultOpen, "%s", label))
                {
                    if (count == 0) ImGui::TextDisabled("No published pages yet.");
                    else for (const auto index : matches)
                    {
                        const auto& page = knowledgeHub.GetPages()[index];
                        if (page.section != section.id) continue;
                        ImGui::PushID(page.id.c_str());
                        if (ImGui::Selectable(page.title.c_str(), index == selectedPage))
                        {
                            selectedPage = index;
                            std::string pageError;
                            if (!knowledgeHub.ReadPage(index, content, pageError)) error = std::move(pageError);
                            else error.clear();
                        }
                        ImGui::PopID();
                    }
                    ImGui::TreePop();
                }
                ImGui::PopID();
            }
            ImGui::EndChild();
            ImGui::SameLine();
            ImGui::BeginChild("DocumentationArticle", ImVec2(0.0F, 0.0F), ImGuiChildFlags_Borders);
            if (!content.empty() && selectedPage < knowledgeHub.GetPages().size())
            {
                const auto& page = knowledgeHub.GetPages()[selectedPage];
                ImGui::TextDisabled("%s · %s · EMBER %s", page.section.c_str(), page.category.c_str(), page.engineVersion.c_str());
                if (!page.sources.empty())
                {
                    ImGui::SeparatorText("Source / API");
                    for (std::size_t sourceIndex = 0; sourceIndex < page.sources.size(); ++sourceIndex)
                    {
                        const auto& source = page.sources[sourceIndex];
                        ImGui::PushID(static_cast<int>(sourceIndex));
                        const std::string label = source.symbol + " · " + source.path +
                            ":" + std::to_string(source.line) + " [" + source.kind + "]";
                        if (ImGui::SmallButton(label.c_str()))
                        {
                            const std::string url = "https://github.com/jonjud/ember/blob/develop/" +
                                source.path + "#L" + std::to_string(source.line);
                            SDL_OpenURL(url.c_str());
                        }
                        ImGui::PopID();
                    }
                }
                ImGui::Separator();
                markdownRenderer.Render(content, knowledgeHub.GetRoot(), renderer);
            }
            else
            {
                ImGui::TextWrapped("Select a page to read. Search by title, summary, category or tag.");
                ImGui::TextDisabled("Tutorials, troubleshooting articles, release notes and runnable example projects will appear here as they are published.");
            }
            ImGui::EndChild();
         }
    }
    ImGui::End();
}

} // namespace ember
