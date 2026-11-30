#include "Engine/Renderer/Renderer2D.hpp"
#include "Engine/Core/Logger.hpp"

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>

#include <array>
#include <cmath>
#include <sstream>

namespace ember
{
namespace
{
class RendererLogStream
{
public:
    explicit RendererLogStream(Logger* logger) : m_logger(logger) {}
    ~RendererLogStream()
    {
        if (m_logger != nullptr) m_logger->Error("Renderer", m_message.str());
    }
    template <typename T>
    RendererLogStream& operator<<(const T& value) { m_message << value; return *this; }
private:
    Logger* m_logger;
    std::ostringstream m_message;
};
}

Renderer2D::~Renderer2D()
{
    Shutdown();
}

bool Renderer2D::Initialize(SDL_Window* window)
{
    if (window == nullptr)
    {
        RendererLogStream{m_logger} << "EMBER: Renderer2D requires a valid window.\n";
        return false;
    }

    if (m_renderer != nullptr)
    {
        Shutdown();
    }

    m_renderer = SDL_CreateRenderer(window, nullptr);
    if (m_renderer == nullptr)
    {
        RendererLogStream{m_logger} << "EMBER: Renderer creation failed: " << SDL_GetError() << '\n';
        return false;
    }

    // Prefer VSync to avoid an unrestricted render loop consuming a CPU core.
    if (!SDL_SetRenderVSync(m_renderer, 1))
    {
        RendererLogStream{m_logger} << "EMBER: VSync could not be enabled: " << SDL_GetError() << '\n';
    }

    return true;
}

void Renderer2D::Shutdown()
{
    for (const auto& [id, texture] : m_textures)
    {
        (void)id;
        SDL_DestroyTexture(texture);
    }
    m_textures.clear();
    m_nextTextureId = 1;

    if (m_renderer != nullptr)
    {
        SDL_DestroyRenderer(m_renderer);
        m_renderer = nullptr;
    }
}

void Renderer2D::Clear(
    std::uint8_t red,
    std::uint8_t green,
    std::uint8_t blue,
    std::uint8_t alpha)
{
    if (m_renderer == nullptr)
    {
        return;
    }

    SDL_SetRenderDrawColor(m_renderer, red, green, blue, alpha);
    SDL_RenderClear(m_renderer);
}

void Renderer2D::DrawFilledRect(
    float x,
    float y,
    float width,
    float height,
    std::uint8_t red,
    std::uint8_t green,
    std::uint8_t blue,
    std::uint8_t alpha)
{
    if (m_renderer == nullptr)
    {
        return;
    }

    const SDL_FRect rectangle{x, y, width, height};
    SDL_SetRenderDrawColor(m_renderer, red, green, blue, alpha);
    SDL_RenderFillRect(m_renderer, &rectangle);
}

void Renderer2D::DrawFilledRect(
    const Transform2D& transform,
    const Camera2D& camera,
    const Vector2& size,
    std::uint8_t red,
    std::uint8_t green,
    std::uint8_t blue,
    std::uint8_t alpha,
    const Vector2& pivot,
    bool legacyPivot)
{
    if (m_renderer == nullptr)
    {
        return;
    }

    const Vector2 scaledSize{
        size.x * transform.scale.x,
        size.y * transform.scale.y
    };
    const Vector2 effectivePivot = legacyPivot ? Vector2{0.5F, 0.5F} : pivot;
    const Vector2 pivotOffset{scaledSize.x * effectivePivot.x, scaledSize.y * effectivePivot.y};
    const float cosine = std::cos(transform.rotation);
    const float sine = std::sin(transform.rotation);
    const Vector2 worldPivot{
        transform.position.x + pivotOffset.x * cosine - pivotOffset.y * sine,
        transform.position.y + pivotOffset.x * sine + pivotOffset.y * cosine
    };

    const std::array<Vector2, 4> localCorners{
        Vector2{-pivotOffset.x, -pivotOffset.y},
        Vector2{scaledSize.x - pivotOffset.x, -pivotOffset.y},
        Vector2{scaledSize.x - pivotOffset.x, scaledSize.y - pivotOffset.y},
        Vector2{-pivotOffset.x, scaledSize.y - pivotOffset.y}
    };

    const SDL_FColor color{
        static_cast<float>(red) / 255.0F,
        static_cast<float>(green) / 255.0F,
        static_cast<float>(blue) / 255.0F,
        static_cast<float>(alpha) / 255.0F
    };
    std::array<SDL_Vertex, 4> vertices{};

    for (std::size_t i = 0; i < localCorners.size(); ++i)
    {
        const Vector2& corner = localCorners[i];
        const Vector2 worldCorner{
            worldPivot.x + corner.x * cosine - corner.y * sine,
            worldPivot.y + corner.x * sine + corner.y * cosine
        };
        const Vector2 screenCorner = camera.WorldToScreen(worldCorner);
        vertices[i] = SDL_Vertex{
            {screenCorner.x, screenCorner.y},
            color,
            {0.0F, 0.0F}
        };
    }

    constexpr int indices[]{0, 1, 2, 0, 2, 3};
    SDL_RenderGeometry(m_renderer, nullptr, vertices.data(),
                       static_cast<int>(vertices.size()), indices, 6);
}

TextureHandle Renderer2D::LoadTexture(
    const std::string& filePath,
    const TextureImportSettings& settings)
{
    if (m_renderer == nullptr || filePath.empty())
    {
        RendererLogStream{m_logger} << "EMBER: Cannot load a texture without an initialized renderer and file path.\n";
        return {};
    }

    SDL_Surface* surface = IMG_Load(filePath.c_str());
    if (surface == nullptr)
    {
        RendererLogStream{m_logger} << "EMBER: Failed to load image '" << filePath << "': " << SDL_GetError() << '\n';
        return {};
    }

    SDL_Surface* uploadSurface = surface;
    if (settings.premultiplyAlpha)
    {
        uploadSurface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        if (uploadSurface == nullptr)
        {
            RendererLogStream{m_logger} << "EMBER: Failed to convert image for premultiplied alpha '" << filePath
                      << "': " << SDL_GetError() << '\n';
            SDL_DestroySurface(surface);
            return {};
        }

        if (SDL_MUSTLOCK(uploadSurface) && !SDL_LockSurface(uploadSurface))
        {
            RendererLogStream{m_logger} << "EMBER: Failed to lock image for alpha processing '" << filePath
                      << "': " << SDL_GetError() << '\n';
            SDL_DestroySurface(uploadSurface);
            SDL_DestroySurface(surface);
            return {};
        }

        for (int y = 0; y < uploadSurface->h; ++y)
        {
            auto* row = static_cast<std::uint8_t*>(uploadSurface->pixels)
                      + static_cast<std::ptrdiff_t>(y) * uploadSurface->pitch;
            for (int x = 0; x < uploadSurface->w; ++x)
            {
                std::uint8_t* pixel = row + static_cast<std::ptrdiff_t>(x) * 4;
                const unsigned int alpha = pixel[3];
                pixel[0] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[0]) * alpha + 127U) / 255U);
                pixel[1] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[1]) * alpha + 127U) / 255U);
                pixel[2] = static_cast<std::uint8_t>((static_cast<unsigned int>(pixel[2]) * alpha + 127U) / 255U);
            }
        }

        if (SDL_MUSTLOCK(uploadSurface))
        {
            SDL_UnlockSurface(uploadSurface);
        }
    }

    SDL_Texture* texture = SDL_CreateTextureFromSurface(m_renderer, uploadSurface);
    if (uploadSurface != surface)
    {
        SDL_DestroySurface(uploadSurface);
    }
    SDL_DestroySurface(surface);

    if (texture == nullptr)
    {
        RendererLogStream{m_logger} << "EMBER: Failed to create texture from '" << filePath << "': " << SDL_GetError() << '\n';
        return {};
    }

    const SDL_ScaleMode scaleMode = settings.filter == TextureFilter::Linear
        ? SDL_SCALEMODE_LINEAR
        : SDL_SCALEMODE_NEAREST;
    if (!SDL_SetTextureScaleMode(texture, scaleMode))
    {
        RendererLogStream{m_logger} << "EMBER: Failed to apply texture filtering for '" << filePath
                  << "': " << SDL_GetError() << '\n';
        SDL_DestroyTexture(texture);
        return {};
    }

    if (settings.premultiplyAlpha && !SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED))
    {
        RendererLogStream{m_logger} << "EMBER: Failed to apply premultiplied alpha blending for '" << filePath
                  << "': " << SDL_GetError() << '\n';
        SDL_DestroyTexture(texture);
        return {};
    }

    const std::uint32_t id = m_nextTextureId++;
    m_textures.emplace(id, texture);
    return {id};
}

void Renderer2D::DestroyTexture(TextureHandle texture)
{
    const auto iterator = m_textures.find(texture.id);
    if (iterator == m_textures.end())
    {
        return;
    }

    SDL_DestroyTexture(iterator->second);
    m_textures.erase(iterator);
}

void Renderer2D::DrawTexture(TextureHandle texture, float x, float y, float width, float height)
{
    if (m_renderer == nullptr)
    {
        return;
    }

    const auto iterator = m_textures.find(texture.id);
    if (iterator == m_textures.end())
    {
        return;
    }

    const SDL_FRect destination{x, y, width, height};
    SDL_RenderTexture(m_renderer, iterator->second, nullptr, &destination);
}

void Renderer2D::DrawTexture(
    TextureHandle texture,
    const Transform2D& transform,
    const Camera2D& camera,
    const Vector2& size,
    std::uint8_t red,
    std::uint8_t green,
    std::uint8_t blue,
    std::uint8_t alpha,
    bool flipX,
    bool flipY,
    const Vector2& pivot,
    bool legacyPivot)
{
    DrawTexture(texture, transform, camera, size, {}, {}, red, green, blue, alpha, flipX, flipY, pivot, legacyPivot);
}

void Renderer2D::DrawTexture(
    TextureHandle texture,
    const Transform2D& transform,
    const Camera2D& camera,
    const Vector2& size,
    const Vector2& sourcePosition,
    const Vector2& sourceSize,
    std::uint8_t red,
    std::uint8_t green,
    std::uint8_t blue,
    std::uint8_t alpha,
    bool flipX,
    bool flipY,
    const Vector2& pivot,
    bool legacyPivot)
{
    if (m_renderer == nullptr) return;
    const auto iterator = m_textures.find(texture.id);
    if (iterator == m_textures.end()) return;

    const Vector2 scaledSize{
        size.x * transform.scale.x,
        size.y * transform.scale.y
    };
    const Vector2 effectivePivot = legacyPivot ? Vector2{0.5F, 0.5F} : pivot;
    const Vector2 pivotOffset{scaledSize.x * effectivePivot.x, scaledSize.y * effectivePivot.y};
    const float cosine = std::cos(transform.rotation);
    const float sine = std::sin(transform.rotation);
    const Vector2 worldPivot{
        transform.position.x + pivotOffset.x * cosine - pivotOffset.y * sine,
        transform.position.y + pivotOffset.x * sine + pivotOffset.y * cosine
    };
    const Vector2 screenSize = camera.WorldToScreenSize(scaledSize);
    const Vector2 screenPivot = camera.WorldToScreen(worldPivot);
    const SDL_FPoint rotationPivot{
        screenSize.x * effectivePivot.x,
        screenSize.y * effectivePivot.y
    };
    const SDL_FRect destination{
        screenPivot.x - rotationPivot.x,
        screenPivot.y - rotationPivot.y,
        screenSize.x,
        screenSize.y
    };

    const bool hasSourceRegion = sourcePosition.x != 0.0F || sourcePosition.y != 0.0F ||
        sourceSize.x != 0.0F || sourceSize.y != 0.0F;
    SDL_FRect sourceRect{sourcePosition.x, sourcePosition.y, sourceSize.x, sourceSize.y};
    const SDL_FRect* source = nullptr;
    if (hasSourceRegion)
    {
        float textureWidth = 0.0F;
        float textureHeight = 0.0F;
        if (!std::isfinite(sourcePosition.x) || !std::isfinite(sourcePosition.y) ||
            !std::isfinite(sourceSize.x) || !std::isfinite(sourceSize.y) ||
            sourcePosition.x < 0.0F || sourcePosition.y < 0.0F ||
            sourceSize.x <= 0.0F || sourceSize.y <= 0.0F ||
            !SDL_GetTextureSize(iterator->second, &textureWidth, &textureHeight) ||
            sourcePosition.x + sourceSize.x > textureWidth ||
            sourcePosition.y + sourceSize.y > textureHeight)
            return;
        source = &sourceRect;
    }

    constexpr double kRadiansToDegrees = 180.0 / 3.14159265358979323846;
    const double screenRotation =
        static_cast<double>(transform.rotation - camera.GetRotation()) * kRadiansToDegrees;

    SDL_SetTextureColorMod(iterator->second, red, green, blue);
    SDL_SetTextureAlphaMod(iterator->second, alpha);
    SDL_RenderTextureRotated(
        m_renderer,
        iterator->second,
        source,
        &destination,
        screenRotation,
        &rotationPivot,
        static_cast<SDL_FlipMode>(
            (flipX ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE) |
            (flipY ? SDL_FLIP_VERTICAL : SDL_FLIP_NONE)));

    SDL_SetTextureColorMod(iterator->second, 255, 255, 255);
    SDL_SetTextureAlphaMod(iterator->second, 255);
}

void Renderer2D::DrawDebugText(float x, float y, const std::string& text,
    std::uint8_t red, std::uint8_t green, std::uint8_t blue, std::uint8_t alpha)
{
    if (m_renderer == nullptr || text.empty()) return;
    SDL_SetRenderDrawColor(m_renderer, red, green, blue, alpha);
    (void)SDL_RenderDebugText(m_renderer, x, y, text.c_str());
}

void Renderer2D::Present()
{
    if (m_renderer != nullptr)
    {
        SDL_RenderPresent(m_renderer);
    }
}
} // namespace ember
