#include "Editor/EditorStudioBrandingPanel.hpp"

#include "Editor/EditorStudioBranding.hpp"

#include <imgui.h>

namespace ember
{
namespace
{
int ResizeBrandNameCallback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
    {
        auto* value = static_cast<std::string*>(data->UserData);
        value->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value->data();
    }
    return 0;
}

ImVec4 ToStudioBrandingColor(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}
}

void EditorStudioBrandingPanel::Draw(EditorContext& context, bool& openRequested,
    std::string& brandName, EditorThemeKind& defaultTheme, float (&accent)[4],
    std::string& validationMessage, const std::function<void()>& saveJson)
{
    if (openRequested)
    {
        ImGui::OpenPopup("Studio Branding");
        openRequested = false;
    }
    if (!ImGui::BeginPopupModal("Studio Branding", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
        return;

    ImGui::TextWrapped("Create a studio branding JSON file for an EMBER Editor distribution.");
    ImGui::TextDisabled("The saved file must be named ember-studio.json and placed beside the Editor executable to activate automatically.");
    ImGui::Spacing();
    ImGui::SetNextItemWidth(360.0F);
    ImGui::InputText("Studio name", brandName.data(), brandName.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeBrandNameCallback, &brandName);
    const char* themeNames[] = {"Dark", "Light"};
    ImGui::SetNextItemWidth(180.0F);
    int themeIndex = defaultTheme == EditorThemeKind::Light ? 1 : 0;
    if (ImGui::Combo("Default theme", &themeIndex, themeNames, 2))
        defaultTheme = themeIndex == 1 ? EditorThemeKind::Light : EditorThemeKind::Dark;
    ImGui::ColorEdit4("Accent color", accent,
        ImGuiColorEditFlags_Float | ImGuiColorEditFlags_AlphaBar);

    EditorStudioBranding branding;
    branding.brandName = brandName;
    branding.defaultTheme = defaultTheme;
    branding.accentColor = {accent[0], accent[1], accent[2], accent[3]};
    std::string validationError;
    const bool valid = EditorStudioBrandingStore::Validate(branding, &validationError);
    if (ImGui::Button("Validate"))
        validationMessage = valid ? "Configuration is valid." : validationError;
    if (!validationMessage.empty())
    {
        if (valid)
            ImGui::TextColored(ToStudioBrandingColor(context.themePalette.success), "%s",
                validationMessage.c_str());
        else
            ImGui::TextColored(ToStudioBrandingColor(context.themePalette.error), "%s",
                validationError.c_str());
    }
    ImGui::Separator();
    ImGui::BeginDisabled(!valid);
    if (ImGui::Button("Save JSON...", ImVec2(140.0F, 0.0F)))
    {
        if (saveJson) saveJson();
    }
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Close", ImVec2(100.0F, 0.0F)))
        ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
} // namespace ember
