#include "Editor/EditorAssetPreviewService.hpp"

#include <array>
#include <cstdint>
#include <iostream>

namespace
{
int failures = 0;

void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    }
    else
    {
        std::cout << "[PASS] " << description << '\n';
    }
}
}

int main()
{
    std::array<std::uint8_t, 16> pixels{
        200, 100, 50, 128, 10, 20, 30, 255,
        80, 40, 20, 0, 99, 88, 77, 66
    };
    Check(ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        pixels.data(), 2, 2, 8),
        "Valid RGBA8 image rows are premultiplied");
    Check(pixels[0] == 100 && pixels[1] == 50 &&
        pixels[2] == 25 && pixels[3] == 128,
        "Half-transparent color channels use rounded alpha multiplication");
    Check(pixels[4] == 10 && pixels[5] == 20 &&
        pixels[6] == 30 && pixels[7] == 255,
        "Fully opaque pixels remain unchanged");
    Check(pixels[8] == 0 && pixels[9] == 0 &&
        pixels[10] == 0 && pixels[11] == 0,
        "Fully transparent pixels have zero premultiplied color");
    Check(pixels[12] == 99 && pixels[13] == 88 &&
        pixels[14] == 77 && pixels[15] == 66,
        "A fully transparent row's alpha is preserved and row padding is untouched");

    std::array<std::uint8_t, 4> onePixel{255, 127, 1, 1};
    Check(ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        onePixel.data(), 1, 1, 4) &&
        onePixel[0] == 1 && onePixel[1] == 1 && onePixel[2] == 0,
        "Low alpha values use deterministic integer rounding");

    Check(!ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        nullptr, 1, 1, 4), "Null pixel storage is rejected");
    Check(!ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        onePixel.data(), 0, 1, 4), "Zero-width images are rejected");
    Check(!ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        onePixel.data(), 1, 1, 3), "Rows shorter than RGBA8 width are rejected");

    if (failures != 0) return 1;
    std::cout << "All Editor asset preview service tests passed.\n";
    return 0;
}
