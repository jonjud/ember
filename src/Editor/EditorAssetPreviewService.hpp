#pragma once

#include "Engine/Resources/AssetMetadata.hpp"

#include <cstdint>

struct SDL_Renderer;
struct SDL_Texture;

namespace ember
{
class AssetRegistry;

class EditorAssetPreviewService
{
public:
    [[nodiscard]] static SDL_Texture* CreateTexture(
        SDL_Renderer* renderer,
        const AssetRegistry& assetRegistry,
        const AssetMetadata& metadata);

    // Premultiplies packed RGBA8 pixels in place. Row padding is left untouched.
    [[nodiscard]] static bool PremultiplyRgbaPixels(
        std::uint8_t* pixels, int width, int height, int pitch) noexcept;
};
} // namespace ember
