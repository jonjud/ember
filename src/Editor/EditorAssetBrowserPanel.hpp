#pragma once

#include "Editor/EditorContext.hpp"
#include "Engine/Audio/AudioEngine.hpp"
#include "Engine/Resources/AssetImportService.hpp"

#include <filesystem>
#include <functional>
#include <string>

namespace ember
{
class EditorAssetBrowserPanel
{
public:
    void Draw(EditorContext& context,
        AssetImportService& assetImportService, AudioEngine& audio,
        AudioSoundHandle& audioPreviewSound, std::string& audioPreviewAssetId,
        std::string& selectedAssetId, char (&assetSearch)[128], int& assetTypeFilter,
        int& textureFilter, bool& premultiplyAlpha, char (&scriptImportSource)[260],
        char (&scenePath)[260], char (&startupScenePath)[260],
        const std::filesystem::path& currentScenePath, bool sceneDirty,
        const std::function<void()>& refreshAssets,
        const std::function<void()>& stopAudioPreview,
        const std::function<void()>& clearPreviewTextures,
        const std::function<void()>& loadSelectedTextureSettings,
        const std::function<void()>& openSelectedScriptSource,
        const std::function<void(const std::filesystem::path&)>& requestLoadScene,
        const std::function<void(const std::filesystem::path&)>& requestNewScene,
        const std::function<bool()>& saveProjectSettings,
        const std::function<void()>& loadScene,
        const std::function<bool()>& saveScene);
};
} // namespace ember
