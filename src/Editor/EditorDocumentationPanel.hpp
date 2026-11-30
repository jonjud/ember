#pragma once

#include "Editor/EditorContext.hpp"

#include <array>
#include <cstddef>
#include <string>

struct SDL_Renderer;

namespace ember
{
class KnowledgeHub;
class MarkdownRenderer;

class EditorDocumentationPanel
{
public:
    void Draw(EditorContext& context, bool& isOpen, KnowledgeHub& knowledgeHub,
        MarkdownRenderer& markdownRenderer, std::array<char, 128>& search,
        std::size_t& selectedPage, std::string& content, std::string& error,
        SDL_Renderer* renderer);
};
} // namespace ember
