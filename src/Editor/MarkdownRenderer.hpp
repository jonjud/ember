#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct SDL_Renderer;
struct SDL_Texture;

namespace ember
{
class MarkdownRenderer
{
public:
    MarkdownRenderer() = default;
    ~MarkdownRenderer();
    MarkdownRenderer(const MarkdownRenderer&) = delete;
    MarkdownRenderer& operator=(const MarkdownRenderer&) = delete;

    void Render(std::string_view markdown, const std::filesystem::path& docsRoot,
        SDL_Renderer* renderer);
    void ClearTextures() noexcept;

    [[nodiscard]] static bool IsSafeExternalUrl(std::string_view url);
    [[nodiscard]] static std::optional<std::filesystem::path> ResolveImagePath(
        const std::filesystem::path& docsRoot, std::string_view source);
    [[nodiscard]] static std::vector<std::string> SplitTableRow(std::string_view row);

private:
    void RenderInline(std::string_view text, const std::filesystem::path& docsRoot,
        SDL_Renderer* renderer);
    void RenderCodeLine(std::string_view line, std::string_view language);
    [[nodiscard]] SDL_Texture* LoadImage(const std::filesystem::path& path,
        SDL_Renderer* renderer);

    SDL_Renderer* m_renderer = nullptr;
    std::unordered_map<std::string, SDL_Texture*> m_images;
};
} // namespace ember
