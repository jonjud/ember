#include "Editor/EditorInputSettingsPanel.hpp"

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>
#include <utility>

namespace ember
{
namespace
{
ImVec4 ToImVec4(const EditorColor& color)
{
    return ImVec4(color.r, color.g, color.b, color.a);
}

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

void InputTextWithString(const char* label, std::string& value)
{
    ImGui::InputText(label, value.data(), value.capacity() + 1,
        ImGuiInputTextFlags_CallbackResize, ResizeStringInputCallback, &value);
}

bool IsDefaultInputAction(std::string_view action)
{
    return action == "MoveLeft" || action == "MoveRight" ||
        action == "MoveUp" || action == "MoveDown";
}
}

void EditorInputSettingsPanel::Draw(EditorContext& context, InputMap& inputMap,
    std::vector<std::string>& customInputActions, std::string& rebindAction,
    bool& replaceActionOnRebind, std::string& newInputActionName,
    std::string& renamedInputActionName, std::string& selectedCustomInputAction,
    const std::function<bool()>& saveInputSettings)
{
    ImGui::SetNextWindowPos(ImVec2(1080.0F, 620.0F), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(440.0F, 420.0F), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Input Settings"))
    {
        ImGui::TextDisabled("Play Mode keyboard actions");
        if (!rebindAction.empty())
        {
            ImGui::TextColored(ToImVec4(context.themePalette.warning),
                "Press a key for %s (Esc to cancel)", rebindAction.c_str());
        }

        const auto drawActionRow = [&](const std::string& action)
        {
            ImGui::PushID(action.c_str());
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(action.c_str());
            ImGui::TableSetColumnIndex(1);
            const auto& bindings = inputMap.GetBindings(action);
            if (bindings.empty())
            {
                ImGui::TextDisabled("Unbound");
            }
            else
            {
                for (std::size_t i = 0; i < bindings.size(); ++i)
                {
                    if (i > 0) ImGui::SameLine();
                    const char* keyName = SDL_GetScancodeName(bindings[i]);
                    ImGui::Text("%s", keyName != nullptr && keyName[0] != '\0' ? keyName : "Unknown");
                }
            }
            ImGui::TableSetColumnIndex(2);
            if (ImGui::SmallButton("Rebind"))
            {
                rebindAction = action;
                replaceActionOnRebind = true;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("+Key"))
            {
                rebindAction = action;
                replaceActionOnRebind = false;
            }
            ImGui::SameLine();
            if (ImGui::SmallButton("Clear"))
            {
                inputMap.ClearAction(action);
                if (!saveInputSettings())
                {
                    std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                        "Could not save input settings");
                }
            }
            ImGui::PopID();
        };

        if (ImGui::BeginTable("InputActionBindings", 3,
            ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
            ImGuiTableFlags_SizingStretchProp))
        {
            ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 100.0F);
            ImGui::TableSetupColumn("Keys", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Edit", ImGuiTableColumnFlags_WidthFixed, 150.0F);
            ImGui::TableHeadersRow();

            drawActionRow("MoveLeft");
            drawActionRow("MoveRight");
            drawActionRow("MoveUp");
            drawActionRow("MoveDown");
            for (const std::string& action : customInputActions)
            {
                drawActionRow(action);
            }
            ImGui::EndTable();
        }

        ImGui::SeparatorText("Create action");
        ImGui::SetNextItemWidth(210.0F);
        InputTextWithString("New action", newInputActionName);
        ImGui::SameLine();
        if (ImGui::Button("Add + Bind"))
        {
            const std::string action = newInputActionName;
            if (action.empty() || IsDefaultInputAction(action) ||
                std::find(customInputActions.begin(), customInputActions.end(), action)
                    != customInputActions.end())
            {
                std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                    "Action name is empty or already exists");
            }
            else
            {
                customInputActions.push_back(action);
                (void)inputMap.CreateAction(action);
                selectedCustomInputAction = action;
                if (saveInputSettings())
                {
                    rebindAction = action;
                    replaceActionOnRebind = false;
                    std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                        "Press a key to bind action: %.170s", action.c_str());
                    newInputActionName.clear();
                }
            }
        }

        ImGui::SeparatorText("Manage custom action");
        if (customInputActions.empty())
        {
            ImGui::TextDisabled("No custom actions yet.");
        }
        else
        {
            if (std::find(customInputActions.begin(), customInputActions.end(),
                selectedCustomInputAction) == customInputActions.end())
            {
                selectedCustomInputAction = customInputActions.front();
                renamedInputActionName = selectedCustomInputAction;
            }
            if (ImGui::BeginCombo("Action", selectedCustomInputAction.c_str()))
            {
                for (const std::string& action : customInputActions)
                {
                    const bool selected = action == selectedCustomInputAction;
                    if (ImGui::Selectable(action.c_str(), selected))
                    {
                        selectedCustomInputAction = action;
                        renamedInputActionName = action;
                    }
                }
                ImGui::EndCombo();
            }
            ImGui::SetNextItemWidth(210.0F);
            InputTextWithString("New name", renamedInputActionName);
            ImGui::SameLine();
            if (ImGui::Button("Rename"))
            {
                const std::string newName = renamedInputActionName;
                if (newName.empty() || IsDefaultInputAction(newName) ||
                    std::find(customInputActions.begin(), customInputActions.end(), newName)
                        != customInputActions.end())
                {
                    std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                        "New action name is empty or already exists");
                }
                else if (inputMap.RenameAction(selectedCustomInputAction, newName))
                {
                    const std::string oldName = selectedCustomInputAction;
                    for (std::string& action : customInputActions)
                    {
                        if (action == oldName) action = newName;
                    }
                    if (rebindAction == oldName) rebindAction = newName;
                    selectedCustomInputAction = newName;
                    (void)saveInputSettings();
                }
            }
            ImGui::SameLine();
            if (ImGui::Button("Delete"))
            {
                const std::string removed = selectedCustomInputAction;
                inputMap.ClearAction(removed);
                customInputActions.erase(
                    std::remove(customInputActions.begin(), customInputActions.end(), removed),
                    customInputActions.end());
                if (rebindAction == removed) rebindAction.clear();
                selectedCustomInputAction = customInputActions.empty()
                    ? std::string{} : customInputActions.front();
                if (!selectedCustomInputAction.empty())
                {
                    renamedInputActionName = selectedCustomInputAction;
                }
                (void)saveInputSettings();
            }
        }

        ImGui::Separator();
        if (ImGui::Button("Reset All to Defaults"))
        {
            inputMap = InputMap::CreateDefaultMovementMap();
            customInputActions.clear();
            selectedCustomInputAction.clear();
            rebindAction.clear();
            (void)saveInputSettings();
            std::snprintf(context.statusMessage, sizeof(context.statusMessage),
                "Input actions restored to default bindings");
        }
        ImGui::TextDisabled("Keys cannot be shared by different actions. Settings save to the project.");
    }
    ImGui::End();
}


}
