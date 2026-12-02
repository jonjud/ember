#include "Editor/EditorAssetPreviewController.hpp"

#include "Editor/EditorAssetPreviewService.hpp"
#include "Engine/Resources/AssetRegistry.hpp"

#include <SDL3/SDL.h>

namespace ember
{
EditorAssetPreviewController::~EditorAssetPreviewController()
{
    ClearTextures();
}

SDL_Texture* EditorAssetPreviewController::GetTexture(
    SDL_Renderer* renderer, const AssetRegistry& registry,
    const AssetMetadata& metadata)
{
    const auto cached = m_textures.find(metadata.assetId);
    if (cached != m_textures.end())
        return cached->second;

    SDL_Texture* texture = EditorAssetPreviewService::CreateTexture(
        renderer, registry, metadata);
    if (texture != nullptr)
        m_textures.emplace(metadata.assetId, texture);
    return texture;
}

void EditorAssetPreviewController::ClearTextures() noexcept
{
    for (const auto& [assetId, texture] : m_textures)
    {
        (void)assetId;
        if (texture != nullptr)
            SDL_DestroyTexture(texture);
    }
    m_textures.clear();
}

void EditorAssetPreviewController::StopAudioPreview(AudioEngine& audio) noexcept
{
    if (m_audioPreviewSound && audio.IsInitialized())
    {
        (void)audio.Stop(m_audioPreviewSound);
        (void)audio.UnloadSound(m_audioPreviewSound);
    }
    m_audioPreviewSound = {};
    m_audioPreviewAssetId.clear();
}
} // namespace ember
