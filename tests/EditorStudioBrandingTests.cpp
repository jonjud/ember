#include "Editor/EditorStudioBranding.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace
{
int failures = 0;
void Check(bool condition, const char* message)
{
    if (!condition) { std::cerr << "[FAIL] " << message << '\n'; ++failures; }
    else std::cout << "[PASS] " << message << '\n';
}
}

int main()
{
    const auto root = std::filesystem::temp_directory_path() /
        "ember_editor_studio_branding_tests";
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
    std::filesystem::create_directories(root, ec);
    const auto path = root / "ember-studio.json";
    std::string error;

    std::ofstream(path) << R"({"schema_version":1,"brand_name":"Northstar Studio","default_theme":"light","accent_color":[0.2,0.4,0.8,1.0]})";
    auto branding = ember::EditorStudioBrandingStore::Load(path, &error);
    Check(branding.has_value(), "Valid studio branding loads");
    Check(branding && branding->brandName == "Northstar Studio",
        "Studio brand name is retained");
    Check(branding && branding->defaultTheme == ember::EditorThemeKind::Light,
        "Studio default theme is retained");
    Check(branding && branding->accentColor.b > 0.79F,
        "Studio accent color is retained");

    Check(ember::EditorStudioBrandingStore::Validate(*branding, &error),
        "Loaded branding passes validation");
    Check(ember::EditorStudioBrandingStore::Save(path, *branding, &error),
        "Valid studio branding saves atomically");
    const auto savedBranding = ember::EditorStudioBrandingStore::Load(path, &error);
    Check(savedBranding && savedBranding->brandName == branding->brandName,
        "Saved studio branding round-trips");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":2,"brand_name":"Bad","default_theme":"dark","accent_color":[0,0,0,1]})";
    Check(!ember::EditorStudioBrandingStore::Load(path, &error),
        "Unsupported studio schema is rejected");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"brand_name":"Bad","default_theme":"dark","accent_color":[0,0,2,1]})";
    Check(!ember::EditorStudioBrandingStore::Load(path, &error),
        "Out-of-range studio accent is rejected");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"brand_name":"","default_theme":"dark","accent_color":[0,0,0,1]})";
    Check(!ember::EditorStudioBrandingStore::Load(path, &error),
        "Empty studio brand name is rejected");

    std::ofstream(path, std::ios::trunc)
        << R"({"schema_version":1,"brand_name":"Bad","default_theme":"custom","accent_color":[0,0,0,1]})";
    Check(!ember::EditorStudioBrandingStore::Load(path, &error),
        "Unsupported studio default theme is rejected");

    std::ofstream(path, std::ios::trunc) << "{ broken";
    Check(!ember::EditorStudioBrandingStore::Load(path, &error),
        "Malformed studio branding JSON is rejected");

    std::filesystem::remove_all(root, ec);
    if (failures != 0) return 1;
    std::cout << "All Editor studio branding tests passed.\n";
    return 0;
}
