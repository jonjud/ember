#pragma once

#include "Engine/Audio/AudioEngine.hpp"
#include "Engine/Resources/AssetMetadata.hpp"

#include <string>
#include <unordered_map>

struct SDL_Renderer;
struct SDL_Texture;

namespace ember
{
class AssetRegistry;

class EditorAssetPreviewController
{
public:
    EditorAssetPreviewController() = default;
    ~EditorAssetPreviewController();

    EditorAssetPreviewController(const EditorAssetPreviewController&) = delete;
    EditorAssetPreviewController& operator=(const EditorAssetPreviewController&) = delete;

    [[nodiscard]] SDL_Texture* GetTexture(
        SDL_Renderer* renderer, const AssetRegistry& registry,
        const AssetMetadata& metadata);
    void ClearTextures() noexcept;
    void StopAudioPreview(AudioEngine& audio) noexcept;

    [[nodiscard]] AudioSoundHandle& AudioPreviewSound() noexcept { return m_audioPreviewSound; }
    [[nodiscard]] std::string& AudioPreviewAssetId() noexcept { return m_audioPreviewAssetId; }

private:
    std::unordered_map<std::string, SDL_Texture*> m_textures;
    AudioSoundHandle m_audioPreviewSound{};
    std::string m_audioPreviewAssetId;
};
} // namespace ember
