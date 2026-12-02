#include "Editor/EditorAssetPreviewService.hpp"

#include "Engine/Resources/AssetRegistry.hpp"
#include "Engine/Core/FileSystem.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <cstddef>
#include <limits>
#include <string>

namespace ember
{
bool EditorAssetPreviewService::PremultiplyRgbaPixels(
    std::uint8_t* pixels, int width, int height, int pitch) noexcept
{
    if (pixels == nullptr || width <= 0 || height <= 0 ||
        width > std::numeric_limits<int>::max() / 4 || pitch < width * 4)
        return false;

    for (int y = 0; y < height; ++y)
    {
        auto* row = pixels + static_cast<std::ptrdiff_t>(y) * pitch;
        for (int x = 0; x < width; ++x)
        {
            std::uint8_t* pixel = row + static_cast<std::ptrdiff_t>(x) * 4;
            const unsigned int alpha = pixel[3];
            pixel[0] = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(pixel[0]) * alpha + 127U) / 255U);
            pixel[1] = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(pixel[1]) * alpha + 127U) / 255U);
            pixel[2] = static_cast<std::uint8_t>(
                (static_cast<unsigned int>(pixel[2]) * alpha + 127U) / 255U);
        }
    }
    return true;
}

SDL_Texture* EditorAssetPreviewService::CreateTexture(
    SDL_Renderer* renderer,
    const AssetRegistry& assetRegistry,
    const AssetMetadata& metadata)
{
    if (renderer == nullptr)
        return nullptr;

    const auto resolvedPath = assetRegistry.GetDirectory().Resolve(metadata.source);
    if (!resolvedPath)
        return nullptr;

    const std::string utf8Path = PathToUtf8(*resolvedPath);
    SDL_Surface* surface = IMG_Load(utf8Path.c_str());
    if (surface == nullptr)
        return nullptr;

    SDL_Surface* uploadSurface = surface;
    if (metadata.texture.premultiplyAlpha)
    {
        uploadSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        if (uploadSurface == nullptr)
        {
            SDL_DestroySurface(surface);
            return nullptr;
        }

        if (SDL_MUSTLOCK(uploadSurface) && !SDL_LockSurface(uploadSurface))
        {
            SDL_DestroySurface(uploadSurface);
            SDL_DestroySurface(surface);
            return nullptr;
        }

        const bool premultiplied = PremultiplyRgbaPixels(
            static_cast<std::uint8_t*>(uploadSurface->pixels),
            uploadSurface->w, uploadSurface->h, uploadSurface->pitch);
        if (SDL_MUSTLOCK(uploadSurface))
            SDL_UnlockSurface(uploadSurface);

        if (!premultiplied)
        {
            SDL_DestroySurface(uploadSurface);
            SDL_DestroySurface(surface);
            return nullptr;
        }
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, uploadSurface);
    if (uploadSurface != surface)
        SDL_DestroySurface(uploadSurface);
    SDL_DestroySurface(surface);

    if (texture == nullptr)
        return nullptr;

    const SDL_ScaleMode scaleMode = metadata.texture.filter == TextureFilter::Linear
        ? SDL_SCALEMODE_LINEAR
        : SDL_SCALEMODE_NEAREST;
    if (!SDL_SetTextureScaleMode(texture, scaleMode))
    {
        SDL_DestroyTexture(texture);
        return nullptr;
    }

    if (metadata.texture.premultiplyAlpha &&
        !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED))
    {
        SDL_DestroyTexture(texture);
        return nullptr;
    }

    return texture;
}
} // namespace ember
