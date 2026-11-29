#include "Editor/MarkdownRenderer.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <imgui.h>

#include <algorithm>
#include <iterator>
#include <cctype>
#include <cmath>
#include <string>
#include <system_error>

namespace ember
{
namespace
{
std::string Trim(std::string value)
{
    const auto first = value.find_first_not_of(" \t");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t");
    return value.substr(first, last - first + 1);
}

bool IsTableSeparator(std::string_view line)
{
    if (line.find('-') == std::string_view::npos) return false;
    for (const char ch : line)
        if (ch != '|' && ch != '-' && ch != ':' && ch != ' ' && ch != '\t')
            return false;
    return true;
}

bool IsWord(char ch)
{
    return std::isalnum(static_cast<unsigned char>(ch)) != 0 || ch == '_';
}

bool IsKeyword(std::string_view token, std::string_view language)
{
    static constexpr std::string_view common[] = {
        "auto", "bool", "break", "case", "catch", "class", "const", "continue",
        "else", "enum", "false", "for", "if", "int", "namespace", "new",
        "nullptr", "private", "public", "return", "static", "struct", "switch",
        "this", "true", "using", "void", "while", "function", "local", "end",
        "then", "do", "nil", "and", "or", "not", "import", "from", "def",
        "async", "await", "let", "var", "const", "export"
    };
    (void)language;
    return std::find(std::begin(common), std::end(common), token) != std::end(common);
}

ImVec4 CodeColor(int kind)
{
    switch (kind)
    {
    case 1: return ImVec4(0.45F, 0.72F, 1.0F, 1.0F); // keyword
    case 2: return ImVec4(0.55F, 0.78F, 0.55F, 1.0F); // string
    case 3: return ImVec4(0.48F, 0.62F, 0.50F, 1.0F); // comment
    case 4: return ImVec4(0.85F, 0.70F, 0.48F, 1.0F); // number
    default: return ImGui::GetStyleColorVec4(ImGuiCol_Text);
    }
}
}

MarkdownRenderer::~MarkdownRenderer()
{
    ClearTextures();
}

void MarkdownRenderer::ClearTextures() noexcept
{
    for (auto& [path, texture] : m_images)
    {
        (void)path;
        if (texture) SDL_DestroyTexture(texture);
    }
    m_images.clear();
    m_renderer = nullptr;
}

bool MarkdownRenderer::IsSafeExternalUrl(std::string_view url)
{
    std::string lower(url);
    std::transform(lower.begin(), lower.end(), lower.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return lower.rfind("https://", 0) == 0 || lower.rfind("http://", 0) == 0;
}

std::optional<std::filesystem::path> MarkdownRenderer::ResolveImagePath(
    const std::filesystem::path& docsRoot, std::string_view source)
{
    if (source.empty() || source.find("://") != std::string_view::npos)
        return std::nullopt;
    const std::filesystem::path relative = std::filesystem::u8path(source);
    if (relative.is_absolute() || relative.has_root_name())
        return std::nullopt;

    std::error_code error;
    const auto root = std::filesystem::weakly_canonical(docsRoot, error);
    if (error) return std::nullopt;
    const auto resolved = std::filesystem::weakly_canonical(root / relative, error);
    if (error) return std::nullopt;

    auto rootIt = root.begin();
    auto pathIt = resolved.begin();
    for (; rootIt != root.end() && pathIt != resolved.end(); ++rootIt, ++pathIt)
        if (*rootIt != *pathIt) return std::nullopt;
    if (rootIt != root.end() || !std::filesystem::is_regular_file(resolved, error) || error)
        return std::nullopt;
    return resolved;
}

std::vector<std::string> MarkdownRenderer::SplitTableRow(std::string_view row)
{
    std::vector<std::string> cells;
    std::size_t begin = 0;
    if (!row.empty() && row.front() == '|') begin = 1;
    std::size_t end = row.size();
    if (end > begin && row[end - 1] == '|') --end;

    std::string cell;
    bool escaped = false;
    for (std::size_t i = begin; i < end; ++i)
    {
        const char ch = row[i];
        if (escaped)
        {
            cell.push_back(ch);
            escaped = false;
        }
        else if (ch == '\\')
        {
            escaped = true;
        }
        else if (ch == '|')
        {
            cells.push_back(Trim(std::move(cell)));
            cell.clear();
        }
        else
        {
            cell.push_back(ch);
        }
    }
    if (escaped) cell.push_back('\\');
    cells.push_back(Trim(std::move(cell)));
    return cells;
}

SDL_Texture* MarkdownRenderer::LoadImage(const std::filesystem::path& path,
    SDL_Renderer* renderer)
{
    if (renderer != m_renderer)
    {
        ClearTextures();
        m_renderer = renderer;
    }
    const std::string key = path.string();
    const auto found = m_images.find(key);
    if (found != m_images.end()) return found->second;
    SDL_Texture* texture = IMG_LoadTexture(renderer, key.c_str());
    if (texture) m_images.emplace(key, texture);
    return texture;
}

void MarkdownRenderer::RenderInline(std::string_view text,
    const std::filesystem::path& docsRoot, SDL_Renderer* renderer)
{
    std::size_t position = 0;
    while (position < text.size())
    {
        const bool image = text.substr(position).rfind("![", 0) == 0;
        const bool link = !image && text[position] == '[';
        if (image || link)
        {
            const std::size_t labelStart = position + (image ? 2 : 1);
            const std::size_t labelEnd = text.find(']', labelStart);
            const std::size_t openParen = labelEnd == std::string_view::npos
                ? labelEnd : labelEnd + 1;
            const std::size_t closeParen = openParen == std::string_view::npos ||
                openParen >= text.size() || text[openParen] != '('
                ? std::string_view::npos : text.find(')', openParen + 1);
            if (labelEnd != std::string_view::npos && closeParen != std::string_view::npos)
            {
                const std::string label(text.substr(labelStart, labelEnd - labelStart));
                const std::string target(text.substr(openParen + 1,
                    closeParen - openParen - 1));
                if (image)
                {
                    const auto path = ResolveImagePath(docsRoot, target);
                    SDL_Texture* texture = path ? LoadImage(*path, renderer) : nullptr;
                    if (texture)
                    {
                        float width = 0.0F, height = 0.0F;
                        if (SDL_GetTextureSize(texture, &width, &height))
                        {
                            const float scale = std::min({1.0F, 520.0F / std::max(width, 1.0F),
                                360.0F / std::max(height, 1.0F)});
                            ImGui::Image((ImTextureID)(intptr_t)texture,
                                ImVec2(width * scale, height * scale));
                        }
                    }
                    else
                    {
                        ImGui::TextDisabled("[Image unavailable: %s]", label.c_str());
                    }
                }
                else if (IsSafeExternalUrl(target))
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35F, 0.68F, 1.0F, 1.0F));
                    if (ImGui::SmallButton(label.c_str()))
                        SDL_OpenURL(target.c_str());
                    ImGui::PopStyleColor();
                }
                else
                {
                    ImGui::TextDisabled("%s", label.c_str());
                }
                ImGui::SameLine(0.0F, 2.0F);
                position = closeParen + 1;
                continue;
            }
        }

        if (text.substr(position).rfind("`", 0) == 0)
        {
            const std::size_t end = text.find('`', position + 1);
            if (end != std::string_view::npos)
            {
                ImGui::TextColored(ImVec4(0.78F, 0.72F, 0.52F, 1.0F), "%.*s",
                    static_cast<int>(end - position - 1), text.data() + position + 1);
                ImGui::SameLine(0.0F, 1.0F);
                position = end + 1;
                continue;
            }
        }

        const std::size_t next = text.find_first_of("[`!", position);
        const std::size_t end = next == std::string_view::npos ? text.size() : next;
        if (end == position)
        {
            ImGui::TextUnformatted(text.data() + position, text.data() + position + 1);
            ImGui::SameLine(0.0F, 1.0F);
            ++position;
        }
        else
        {
            ImGui::TextWrapped("%.*s", static_cast<int>(end - position),
                text.data() + position);
            position = end;
        }
    }
}

void MarkdownRenderer::RenderCodeLine(std::string_view line, std::string_view language)
{
    std::size_t i = 0;
    while (i < line.size())
    {
        int kind = 0;
        std::size_t end = i;
        if (line.substr(i).rfind("//", 0) == 0 || line.substr(i).rfind("--", 0) == 0 ||
            line.substr(i).rfind("#", 0) == 0)
        {
            kind = 3;
            end = line.size();
        }
        else if (line[i] == '"' || line[i] == '\'')
        {
            kind = 2;
            const char quote = line[i];
            end = i + 1;
            while (end < line.size() && line[end] != quote)
            {
                if (line[end] == '\\' && end + 1 < line.size()) ++end;
                ++end;
            }
            if (end < line.size()) ++end;
        }
        else if (std::isdigit(static_cast<unsigned char>(line[i])) != 0)
        {
            kind = 4;
            end = i + 1;
            while (end < line.size() && (std::isalnum(static_cast<unsigned char>(line[end])) ||
                line[end] == '.')) ++end;
        }
        else if (IsWord(line[i]))
        {
            end = i + 1;
            while (end < line.size() && IsWord(line[end])) ++end;
            if (IsKeyword(line.substr(i, end - i), language)) kind = 1;
        }
        else
        {
            end = i + 1;
            while (end < line.size() && !IsWord(line[end]) && line[end] != '"' &&
                line[end] != '\'' && std::isdigit(static_cast<unsigned char>(line[end])) == 0)
                ++end;
        }
        const std::string token(line.substr(i, end - i));
        ImGui::TextColored(CodeColor(kind), "%s", token.c_str());
        ImGui::SameLine(0.0F, 0.0F);
        i = end;
    }
    ImGui::NewLine();
}

void MarkdownRenderer::Render(std::string_view markdown,
    const std::filesystem::path& docsRoot, SDL_Renderer* renderer)
{
    if (renderer != m_renderer)
    {
        ClearTextures();
        m_renderer = renderer;
    }

    std::vector<std::string> lines;
    std::size_t position = 0;
    while (position < markdown.size())
    {
        const std::size_t end = markdown.find('\n', position);
        std::string line(markdown.substr(position,
            end == std::string_view::npos ? std::string_view::npos : end - position));
        if (!line.empty() && line.back() == '\r') line.pop_back();
        lines.push_back(std::move(line));
        position = end == std::string_view::npos ? markdown.size() : end + 1;
    }

    bool inCode = false;
    std::string codeLanguage;
    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::string& line = lines[i];
        if (line.rfind("```", 0) == 0)
        {
            inCode = !inCode;
            codeLanguage = inCode ? Trim(line.substr(3)) : std::string{};
            ImGui::Spacing();
            continue;
        }
        if (inCode)
        {
            RenderCodeLine(line, codeLanguage);
            continue;
        }

        if (i + 1 < lines.size() && line.find('|') != std::string::npos &&
            IsTableSeparator(lines[i + 1]))
        {
            const auto header = SplitTableRow(line);
            const int columns = static_cast<int>(header.size());
            if (columns > 0 && ImGui::BeginTable(("MarkdownTable" + std::to_string(i)).c_str(),
                columns, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                ImGuiTableFlags_SizingStretchProp))
            {
                ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
                for (const auto& cell : header)
                {
                    ImGui::TableNextColumn();
                    RenderInline(cell, docsRoot, renderer);
                }
                i += 2;
                while (i < lines.size() && lines[i].find('|') != std::string::npos)
                {
                    const auto cells = SplitTableRow(lines[i]);
                    ImGui::TableNextRow();
                    for (int column = 0; column < columns; ++column)
                    {
                        ImGui::TableNextColumn();
                        if (static_cast<std::size_t>(column) < cells.size())
                            RenderInline(cells[static_cast<std::size_t>(column)], docsRoot, renderer);
                    }
                    ++i;
                }
                ImGui::EndTable();
                if (i > 0) --i;
                continue;
            }
        }

        if (line.rfind("# ", 0) == 0)
        {
            ImGui::Spacing();
            ImGui::Text("%s", line.substr(2).c_str());
            ImGui::Separator();
        }
        else if (line.rfind("## ", 0) == 0)
        {
            ImGui::Spacing();
            ImGui::Text("%s", line.substr(3).c_str());
        }
        else if (line.rfind("### ", 0) == 0)
        {
            ImGui::Text("%s", line.substr(4).c_str());
        }
        else if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0)
        {
            ImGui::Bullet();
            ImGui::SameLine();
            RenderInline(std::string_view(line).substr(2), docsRoot, renderer);
        }
        else if (line.rfind("> ", 0) == 0)
        {
            ImGui::TextDisabled("%s", line.substr(2).c_str());
        }
        else if (!line.empty() && line != "---")
        {
            RenderInline(line, docsRoot, renderer);
        }
        else
        {
            ImGui::Spacing();
        }
    }
}
} // namespace ember
