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
    std::array<std::uint8_t, 24> pixels{
        200, 100, 50, 128, 10, 20, 30, 255, 99, 88, 77, 66,
        80, 40, 20, 0, 30, 60, 90, 255, 11, 22, 33, 44
    };
    Check(ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        pixels.data(), 2, 2, 12),
        "Valid RGBA8 image rows are premultiplied");
    Check(pixels[0] == 100 && pixels[1] == 50 &&
        pixels[2] == 25 && pixels[3] == 128,
        "Half-transparent color channels use rounded alpha multiplication");
    Check(pixels[4] == 10 && pixels[5] == 20 &&
        pixels[6] == 30 && pixels[7] == 255,
        "Fully opaque pixels remain unchanged");
    Check(pixels[12] == 0 && pixels[13] == 0 &&
        pixels[14] == 0 && pixels[15] == 0,
        "Fully transparent pixels have zero premultiplied color");
    Check(pixels[16] == 30 && pixels[17] == 60 &&
        pixels[18] == 90 && pixels[19] == 255,
        "Opaque pixels on later rows remain unchanged");
    Check(pixels[8] == 99 && pixels[9] == 88 &&
        pixels[10] == 77 && pixels[11] == 66 &&
        pixels[20] == 11 && pixels[21] == 22 &&
        pixels[22] == 33 && pixels[23] == 44,
        "Row padding is left untouched");

    std::array<std::uint8_t, 4> onePixel{255, 127, 1, 1};
    Check(ember::EditorAssetPreviewService::PremultiplyRgbaPixels(
        onePixel.data(), 1, 1, 4) &&
        onePixel[0] == 1 && onePixel[1] == 0 && onePixel[2] == 0,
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
