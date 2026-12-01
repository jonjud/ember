#include "Editor/EditorComponentSetup.hpp"

#include "Engine/Physics/PhysicsComponentRegistration.hpp"
#include "Engine/Scene/AnimationComponentRegistration.hpp"
#include "Engine/Scene/AudioComponentRegistration.hpp"
#include "Engine/Scripting/ScriptComponentRegistration.hpp"
#include "Engine/UI/UIComponentRegistration.hpp"

namespace ember
{
namespace
{
class EditorNoteComponent final : public Component
{
public:
    std::string text = "New note";

    [[nodiscard]] std::unique_ptr<Component> Clone() const override
    {
        return std::make_unique<EditorNoteComponent>(*this);
    }
};
} // namespace

bool RegisterEditorComponents(ComponentRegistry& registry, std::string* error)
{
    if (error != nullptr) error->clear();

    registry.Register<EditorNoteComponent>("ember.note", "Note",
        [](const Component& component) -> nlohmann::json
        {
            return nlohmann::json{
                {"text", static_cast<const EditorNoteComponent&>(component).text}};
        },
        [](Component& component, const nlohmann::json& data)
        {
            if (!data.is_object() || !data.contains("text") ||
                !data.at("text").is_string())
                return false;
            const std::string text = data.at("text").get<std::string>();
            if (text.size() > 4096) return false;
            static_cast<EditorNoteComponent&>(component).text = text;
            return true;
        });
    (void)registry.RegisterProperty<EditorNoteComponent>(
        "ember.note", "text", "Text", &EditorNoteComponent::text);

    const auto fail = [error](const char* message)
    {
        if (error != nullptr) *error = message;
        return false;
    };

    if (!RegisterPhysicsComponents(registry))
        return fail("Physics component registration failed.");
    if (!RegisterAnimationComponents(registry))
        return fail("Animation component registration failed.");
    if (!RegisterAudioComponents(registry))
        return fail("Audio component registration failed.");
    if (!RegisterScriptComponent(registry))
        return fail("Script component registration failed.");
    if (!RegisterUIComponents(registry))
        return fail("UI component registration failed.");

    return true;
}
} // namespace ember
