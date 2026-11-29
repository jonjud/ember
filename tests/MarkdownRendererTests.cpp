#include "Editor/MarkdownRenderer.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (condition) std::cout << "[PASS] " << message << '\n';
    else { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
}
}

int main()
{
    using ember::MarkdownRenderer;
    Check(MarkdownRenderer::IsSafeExternalUrl("https://example.com/docs"),
        "allows HTTPS documentation links");
    Check(MarkdownRenderer::IsSafeExternalUrl("http://example.com"),
        "allows HTTP links");
    Check(!MarkdownRenderer::IsSafeExternalUrl("javascript:alert(1)"),
        "rejects javascript URLs");
    Check(!MarkdownRenderer::IsSafeExternalUrl("file:///C:/secret.txt"),
        "rejects file URLs");
    Check(!MarkdownRenderer::IsSafeExternalUrl("//example.com"),
        "rejects protocol-relative URLs");

    const auto cells = MarkdownRenderer::SplitTableRow("| Name | Value\\|Unit |");
    Check(cells.size() == 2 && cells[0] == "Name" && cells[1] == "Value|Unit",
        "splits Markdown table cells and preserves escaped separators");

    const auto root = std::filesystem::temp_directory_path() / "ember_markdown_renderer_tests";
    std::error_code ignored;
    std::filesystem::remove_all(root, ignored);
    std::filesystem::create_directories(root / "images");
    {
        std::ofstream image(root / "images" / "sample.png", std::ios::binary);
        image << "test";
    }
    Check(MarkdownRenderer::ResolveImagePath(root, "images/sample.png").has_value(),
        "resolves a relative image inside documentation root");
    Check(!MarkdownRenderer::ResolveImagePath(root, "../outside.png").has_value(),
        "rejects image paths escaping documentation root");
    Check(!MarkdownRenderer::ResolveImagePath(root, "https://example.com/image.png").has_value(),
        "keeps remote images disabled for offline and privacy safety");
    Check(!MarkdownRenderer::ResolveImagePath(root, "file:///secret.png").has_value(),
        "rejects absolute file URLs for images");

    std::filesystem::remove_all(root, ignored);
    return failures == 0 ? 0 : 1;
}
