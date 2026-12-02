#include "Editor/EditorApplication.hpp"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace
{
void SetStatusMessage(std::string& statusMessage, const char* format, ...)
{
    // Preserve the previous 255-character display limit while allowing the
    // owning Editor state to use std::string instead of a fixed member buffer.
    char buffer[256]{};
    va_list arguments;
    va_start(arguments, format);
    (void)std::vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    statusMessage.assign(buffer);
}
}

namespace ember
{
void EditorApplication::RefreshAssets()
{
    m_assetPreviewController.StopAudioPreview(m_audio);
    m_assetPreviewController.ClearTextures();
    const bool scanSucceeded = m_assetRegistry.Scan();
    const bool importScanSucceeded = m_assetImportService.Scan();
    if (!m_selectedAssetId.empty() && m_assetRegistry.Find(m_selectedAssetId) == nullptr)
    {
        m_selectedAssetId.clear();
        m_importSettingsAssetId.clear();
    }

    if (scanSucceeded && importScanSucceeded)
    {
        m_logger.Info("Assets", "Asset scan completed");
        SetStatusMessage(m_statusMessage,
            "Asset scan complete: %zu assets, %zu diagnostics",
            m_assetRegistry.GetAssetCount(), m_assetRegistry.GetDiagnostics().size());
    }
    else
    {
        const auto& diagnostics = m_assetRegistry.GetDiagnostics();
        const char* reason = diagnostics.empty() ? "Asset scan failed." : diagnostics.front().message.c_str();
        m_logger.Error("Assets", reason);
        SetStatusMessage(m_statusMessage, "Asset scan failed: %.210s", reason);
    }
}

void EditorApplication::LoadSelectedTextureSettings()
{
    m_importSettingsAssetId = m_selectedAssetId;
    const AssetMetadata* metadata = m_assetImportService.FindAsset(m_selectedAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Texture)
    {
        m_textureFilter = 0;
        m_premultiplyAlpha = false;
        return;
    }

    m_textureFilter = metadata->texture.filter == TextureFilter::Linear ? 1 : 0;
    m_premultiplyAlpha = metadata->texture.premultiplyAlpha;
}
} // namespace ember
} // namespace ember
