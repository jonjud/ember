#include "Editor/EditorAssetBrowserPanel.hpp"

#include "Engine/Core/FileSystem.hpp"

#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace
{
int ResizeStringInputCallback(ImGuiInputTextCallbackData* data)
{
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize)
    {
        auto* value = static_cast<std::string*>(data->UserData);
        value->resize(static_cast<std::size_t>(data->BufTextLen));
        data->Buf = value->data();
    }
    return 0;
}

void InputText(const char* label, std::string& value)
{
    ImGui::InputText(label, value.data(), value.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeStringInputCallback, &value);
}

const char* AssetTypeName(ember::AssetType type)
{
    switch (type)
    {
    case ember::AssetType::Texture: return "Texture";
    case ember::AssetType::Audio: return "Audio";
    case ember::AssetType::Scene: return "Scene";
    case ember::AssetType::Script: return "Script";
    }
    return "Unknown";
}

bool MatchesAssetType(ember::AssetType type, int filter)
{
    return filter == 0 ||
        (filter == 1 && type == ember::AssetType::Texture) ||
        (filter == 2 && type == ember::AssetType::Audio) ||
        (filter == 3 && type == ember::AssetType::Scene) ||
        (filter == 4 && type == ember::AssetType::Script);
}
}

namespace ember
{
void EditorAssetBrowserPanel::Draw(EditorContext& context,
    AssetImportService& assetImportService, AudioEngine& audio,
    AudioSoundHandle& audioPreviewSound, std::string& audioPreviewAssetId,
    std::string& selectedAssetId, std::string& assetSearch, int& assetTypeFilter,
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
    const std::function<bool()>& saveScene)
{
    ImGui::SetNextWindowPos(ImVec2(280.0F, 650.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(800.0F, 220.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Asset Browser"))
    {
        ImGui::Text("Asset root: %s", context.assetRegistry.GetDirectory().GetRoot().string().c_str());
        ImGui::SameLine();
        if (ImGui::SmallButton("Refresh")) refreshAssets();
        ImGui::SameLine();
        ImGui::TextDisabled("%zu indexed assets | %zu diagnostics",
            context.assetRegistry.GetAssetCount(), context.assetRegistry.GetDiagnostics().size());

        InputText("Search", assetSearch);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(120.0F);
        ImGui::Combo("Type", &assetTypeFilter, "All\0Textures\0Audio\0Scenes\0Scripts\0");

        std::vector<const AssetMetadata*> assets;
        assets.reserve(context.assetRegistry.GetAssets().size());
        for (const auto& [assetId, metadata] : context.assetRegistry.GetAssets())
        {
            (void)assetId;
            if (!MatchesAssetType(metadata.type, assetTypeFilter)) continue;
            const std::string source = metadata.source.generic_string();
            if (!assetSearch.empty() &&
                metadata.assetId.find(assetSearch) == std::string::npos &&
                source.find(assetSearch) == std::string::npos) continue;
            assets.push_back(&metadata);
        }
        std::sort(assets.begin(), assets.end(), [](const AssetMetadata* left, const AssetMetadata* right)
        {
            return left->source.generic_string() < right->source.generic_string();
        });

        if (ImGui::BeginTable("AssetList", 3,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY,
            ImVec2(0.0F, 105.0F)))
        {
            ImGui::TableSetupColumn("Asset", ImGuiTableColumnFlags_WidthStretch, 0.45F);
            ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_WidthFixed, 85.0F);
            ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthStretch, 0.55F);
            ImGui::TableHeadersRow();

            for (const AssetMetadata* metadata : assets)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                const bool selected = selectedAssetId == metadata->assetId;
                const std::string label = metadata->assetId + "##asset";
                if (ImGui::Selectable(label.c_str(), selected, ImGuiSelectableFlags_SpanAllColumns))
                {
                    if (selectedAssetId != metadata->assetId) stopAudioPreview();
                    selectedAssetId = metadata->assetId;
                    loadSelectedTextureSettings();
                }
                ImGui::TableSetColumnIndex(1);
                std::string typeLabel = AssetTypeName(metadata->type);
                if (metadata->type == AssetType::Script)
                    typeLabel += metadata->scriptLanguage.empty() ? " / Unassigned" : " / " + metadata->scriptLanguage;
                ImGui::TextUnformatted(typeLabel.c_str());
                ImGui::TableSetColumnIndex(2);
                const std::string source = metadata->source.generic_string();
                ImGui::TextUnformatted(source.c_str());
            }
            ImGui::EndTable();
        }

        const AssetMetadata* selected = context.assetRegistry.Find(selectedAssetId);
        if (selected != nullptr)
        {
            ImGui::Separator();
            ImGui::Text("Selected: %s (%s)", selected->assetId.c_str(), AssetTypeName(selected->type));
            ImGui::Text("Source: %s", selected->source.generic_string().c_str());
            if (selected->type == AssetType::Script)
            {
                ImGui::Text("Language: %s", selected->scriptLanguage.empty()
                    ? "Unassigned" : selected->scriptLanguage.c_str());
                ImGui::TextDisabled("%s", selected->scriptLanguage == "lua"
                    ? "Runtime backend: Lua 5.5.1 (available in Play Mode)"
                    : "Runtime backend: no matching backend is currently available");
            }

            if (selected->type == AssetType::Script)
            {
                ImGui::SeparatorText("Script Actions");
                ImGui::BeginDisabled(context.isPlaying);
                if (ImGui::Button("Open in Script Source Editor"))
                {
                    openSelectedScriptSource();
                }
                ImGui::EndDisabled();
                ImGui::TextDisabled("Edit text-based Script assets directly in the Editor (64 KiB limit).");
            }

            if (selected->type == AssetType::Scene)
            {
                ImGui::SeparatorText("Scene Actions");
                const std::filesystem::path projectRelativeScene =
                    context.projectConfiguration.assetDirectory / selected->source;
                if (ImGui::Button("Open Selected Scene"))
                {
                    requestLoadScene(projectRelativeScene);
                }
                ImGui::SameLine();
                if (ImGui::Button("Set as Startup Scene"))
                {
                    const std::string path = PathToUtf8(projectRelativeScene);
                    std::snprintf(startupScenePath, sizeof(startupScenePath),
                        "%s", path.c_str());
                    if (saveProjectSettings())
                    {
                        std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                            "Startup scene set: %.190s", path.c_str());
                    }
                }
            }
            else if (selected->type == AssetType::Texture)
            {
                ImGui::SeparatorText("Texture Import Settings");
                ImGui::SetNextItemWidth(150.0F);
                ImGui::Combo("Filter", &textureFilter, "Nearest\0Linear\0");
                ImGui::Checkbox("Premultiply Alpha", &premultiplyAlpha);
                ImGui::SameLine();
                if (ImGui::Button("Apply Settings"))
                {
                    TextureImportSettings settings;
                    settings.filter = textureFilter == 1 ? TextureFilter::Linear : TextureFilter::Nearest;
                    settings.premultiplyAlpha = premultiplyAlpha;
                    std::string error;
                    if (assetImportService.UpdateTextureSettings(selectedAssetId, settings, &error))
                    {
                        clearPreviewTextures();
                        (void)context.assetRegistry.Scan();
                        std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                            "Saved import settings for %.180s", selectedAssetId.c_str());
                    }
                    else
                    {
                        std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                            "Import settings failed: %.200s", error.c_str());
                    }
                }
                ImGui::TextDisabled("Changes are saved to the .emberasset sidecar. Reload runtime assets to apply.");
            }
            else if (selected->type == AssetType::Audio)
            {
                ImGui::SeparatorText("Audio Preview");
                const bool previewLoaded = audioPreviewSound &&
                    audioPreviewAssetId == selected->assetId;
                const bool previewPlaying = previewLoaded &&
                    audio.IsPlaying(audioPreviewSound);
                ImGui::BeginDisabled(context.isPlaying || !audio.IsInitialized());
                if (ImGui::Button(previewPlaying ? "Stop Preview" : "Play Preview"))
                {
                    if (previewPlaying)
                    {
                        if (audio.Stop(audioPreviewSound))
                            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                "Audio preview stopped");
                        else
                            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                "Could not stop audio preview");
                    }
                    else
                    {
                        if (!previewLoaded)
                        {
                            stopAudioPreview();
                            const auto path = context.assetRegistry.GetDirectory().Resolve(selected->source);
                            if (!path)
                            {
                                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                    "Audio preview path is invalid or outside the asset directory");
                            }
                            else
                            {
                                audioPreviewSound = audio.LoadSound(*path, false);
                                if (audioPreviewSound)
                                    audioPreviewAssetId = selected->assetId;
                                else
                                    std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                        "Could not load audio preview: %.170s", selected->source.string().c_str());
                            }
                        }

                        if (audioPreviewSound && audio.Play(audioPreviewSound))
                        {
                            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                "Playing audio preview: %.180s", selected->assetId.c_str());
                        }
                        else if (audioPreviewSound)
                        {
                            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                                "Could not start audio preview");
                        }
                    }
                }
                ImGui::EndDisabled();
                if (!audio.IsInitialized())
                    ImGui::TextDisabled("Audio device is unavailable; preview is disabled.");
                else
                    ImGui::TextDisabled("Preview plays once through the Editor audio device.");
            }
            else
            {
                ImGui::TextDisabled("No additional actions are available for this asset type.");
            }
        }
        else if (!selectedAssetId.empty())
        {
            ImGui::TextDisabled("The previously selected asset is no longer indexed.");
        }


        ImGui::SeparatorText("Import Script Source");
        ImGui::SetNextItemWidth(360.0F);
        ImGui::InputText("Asset-relative source path", scriptImportSource, sizeof(scriptImportSource));
        ImGui::SameLine();
        ImGui::BeginDisabled(context.isPlaying || scriptImportSource[0] == '\0');
        if (ImGui::Button("Import Script"))
        {
            std::string error;
            if (assetImportService.ImportScript(scriptImportSource, &error))
            {
                (void)context.assetRegistry.Scan();
                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                    "Imported Script asset: %.180s", scriptImportSource);
                scriptImportSource[0] = '\0';
            }
            else
            {
                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                    "Script import failed: %.190s", error.c_str());
            }
        }
        ImGui::EndDisabled();
        ImGui::TextDisabled("Use a path relative to the asset root. .lua files are tagged for Lua 5.5.1; other text formats remain unassigned until a matching backend is available.");

        if (ImGui::CollapsingHeader("Import / Scan Diagnostics"))
        {
            const auto& diagnostics = context.assetRegistry.GetDiagnostics();
            if (diagnostics.empty())
            {
                ImGui::TextDisabled("No asset diagnostics.");
            }
            else
            {
                for (const auto& diagnostic : diagnostics)
                {
                    ImGui::PushID(&diagnostic);
                    ImGui::TextWrapped("%s: %s",
                        diagnostic.path.string().c_str(), diagnostic.message.c_str());
                    ImGui::PopID();
                }
            }
        }

        ImGui::Separator();
        ImGui::SeparatorText("Scene Manager");
        ImGui::BeginDisabled(context.isPlaying);
        ImGui::SetNextItemWidth(330.0F);
        ImGui::InputText("Project-relative scene path", scenePath, sizeof(scenePath));
        if (ImGui::Button("New Scene"))
        {
            requestNewScene(context.projectConfiguration.assetDirectory / "scenes/untitled.emberscene");
        }
        ImGui::SameLine();
        if (ImGui::Button("Load Scene")) loadScene();
        ImGui::SameLine();
        if (ImGui::Button("Save Scene")) (void)saveScene();
        ImGui::SameLine();
        if (ImGui::Button("Set Current as Startup"))
        {
            std::snprintf(startupScenePath, sizeof(startupScenePath),
                "%s", PathToUtf8(currentScenePath).c_str());
            if (saveProjectSettings())
            {
                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                    "Current scene saved as project startup scene");
            }
        }
        ImGui::EndDisabled();
        ImGui::TextDisabled("Load path is project-relative. Save Scene writes to the current scene path.");
        ImGui::TextDisabled(sceneDirty ? "Unsaved scene changes (*)" : "Scene saved");
    }
    ImGui::End();
}

} // namespace ember
