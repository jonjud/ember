#pragma once

#include "Engine/Scene/Component.hpp"
#include "Engine/Scene/RenderComponent2D.hpp"
#include "Engine/Scene/Transform2D.hpp"

#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <exception>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace ember
{
using EntityId = std::uint64_t;

class Scene;
class SceneSerializer;

struct MovementComponent2D
{
    bool enabled = false;
    float speed = 240.0F;
};

// An entity is a lightweight scene object with identity, transform, render data,
// and an extensible collection of runtime behavior components.
class Entity
{
public:
    [[nodiscard]] EntityId GetId() const { return m_id; }
    // Parent/child links are Scene-owned relationships; zero denotes a root Entity.
    [[nodiscard]] EntityId GetParentId() const { return m_parentId; }
    [[nodiscard]] const std::string& GetName() const { return m_name; }
    void SetName(std::string name) { m_name = std::move(name); }
    [[nodiscard]] Transform2D& GetTransform() { return m_transform; }
    [[nodiscard]] const Transform2D& GetTransform() const { return m_transform; }
    [[nodiscard]] RenderComponent2D& GetRenderComponent() { return m_renderComponent; }
    [[nodiscard]] const RenderComponent2D& GetRenderComponent() const { return m_renderComponent; }
    [[nodiscard]] MovementComponent2D& GetMovementComponent() { return m_movementComponent; }
    [[nodiscard]] const MovementComponent2D& GetMovementComponent() const { return m_movementComponent; }

    template <typename T, typename... Args>
    T& AddComponent(Args&&... args)
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from ember::Component");
        if (m_componentsStarted)
        {
            throw std::logic_error("Components cannot be added while their Scene is running.");
        }
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        T& result = *component;
        m_components.push_back(std::move(component));
        try { m_componentFaulted.push_back(false); }
        catch (...) { m_components.pop_back(); throw; }
        return result;
    }

    Component& AddComponent(std::unique_ptr<Component> component)
    {
        if (m_componentsStarted)
            throw std::logic_error("Components cannot be added while their Scene is running.");
        if (!component) throw std::invalid_argument("Cannot add a null component.");
        Component& result = *component;
        m_components.push_back(std::move(component));
        try { m_componentFaulted.push_back(false); }
        catch (...) { m_components.pop_back(); throw; }
        return result;
    }

    // Expose component ownership as read-only. Structural changes must pass
    // through AddComponent/RemoveComponent so Scene lifecycle guards cannot be bypassed.
    [[nodiscard]] const std::vector<std::unique_ptr<Component>>& GetComponents() const { return m_components; }
    [[nodiscard]] bool CanModifyComponents() const { return !m_componentsStarted; }

    void ReserveComponentCapacity(std::size_t capacity)
    {
        if (m_componentsStarted)
            throw std::logic_error("Component storage cannot be prepared while the Scene is running.");
        m_components.reserve(capacity);
    }

    bool RemoveComponent(const Component* component)
    {
        if (m_componentsStarted)
            throw std::logic_error("Components cannot be removed while their Scene is running.");
        const auto it = std::find_if(m_components.begin(), m_components.end(),
            [component](const std::unique_ptr<Component>& value) { return value.get() == component; });
        if (it == m_components.end()) return false;
        const auto index = static_cast<std::size_t>(std::distance(m_components.begin(), it));
        m_components.erase(it);
        if (index < m_componentFaulted.size()) m_componentFaulted.erase(m_componentFaulted.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

    template <typename T>
    [[nodiscard]] T* GetComponent()
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from ember::Component");
        for (const auto& component : m_components)
        {
            if (auto* result = dynamic_cast<T*>(component.get())) return result;
        }
        return nullptr;
    }

    template <typename T>
    [[nodiscard]] const T* GetComponent() const
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from ember::Component");
        for (const auto& component : m_components)
        {
            if (const auto* result = dynamic_cast<const T*>(component.get())) return result;
        }
        return nullptr;
    }

    template <typename T>
    [[nodiscard]] bool HasComponent() const { return GetComponent<T>() != nullptr; }

    template <typename T>
    bool RemoveComponent()
    {
        static_assert(std::is_base_of_v<Component, T>, "T must derive from ember::Component");
        if (m_componentsStarted)
        {
            throw std::logic_error("Components cannot be removed while their Scene is running.");
        }
        const auto it = std::find_if(m_components.begin(), m_components.end(),
            [](const std::unique_ptr<Component>& component)
            {
                return dynamic_cast<T*>(component.get()) != nullptr;
            });
        if (it == m_components.end()) return false;
        const auto index = static_cast<std::size_t>(std::distance(m_components.begin(), it));
        m_components.erase(it);
        if (index < m_componentFaulted.size()) m_componentFaulted.erase(m_componentFaulted.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

    [[nodiscard]] bool IsActive() const { return m_active; }
    void SetActive(bool active) { m_active = active; }

private:
    friend class Scene;
    friend class SceneSerializer;

    Entity(EntityId id, std::string name) : m_id(id), m_name(std::move(name)) {}

    void CopyComponentsTo(Entity& destination) const
    {
        destination.m_components.reserve(m_components.size());
        destination.m_componentFaulted.assign(m_components.size(), false);
        for (const auto& component : m_components)
        {
            auto copy = component->Clone();
            if (!copy) throw std::logic_error("Component::Clone returned a null component.");
            destination.m_components.push_back(std::move(copy));
        }
    }

    void StartComponents(std::vector<std::string>& diagnostics) noexcept
    {
        m_componentsStarted = true;
        std::fill(m_componentFaulted.begin(), m_componentFaulted.end(), false);
        for (std::size_t index = 0; index < m_components.size(); ++index)
        {
            try { m_components[index]->OnCreate(*this); }
            catch (const std::exception& exception) { FaultComponent(index, "OnCreate", exception.what(), diagnostics); }
            catch (...) { FaultComponent(index, "OnCreate", "unknown exception", diagnostics); }
        }
    }

    void UpdateComponents(float deltaSeconds, std::vector<std::string>& diagnostics) noexcept
    {
        for (std::size_t index = 0; index < m_components.size(); ++index)
        {
            if (m_componentFaulted[index]) continue;
            try { m_components[index]->OnUpdate(*this, deltaSeconds); }
            catch (const std::exception& exception) { FaultComponent(index, "OnUpdate", exception.what(), diagnostics); }
            catch (...) { FaultComponent(index, "OnUpdate", "unknown exception", diagnostics); }
        }
    }

    void UpdateComponents(float deltaSeconds, const InputActionState& input,
        std::vector<std::string>& diagnostics) noexcept
    {
        for (std::size_t index = 0; index < m_components.size(); ++index)
        {
            if (m_componentFaulted[index]) continue;
            try { m_components[index]->OnUpdate(*this, deltaSeconds, input); }
            catch (const std::exception& exception) { FaultComponent(index, "OnUpdate", exception.what(), diagnostics); }
            catch (...) { FaultComponent(index, "OnUpdate", "unknown exception", diagnostics); }
        }
    }

    void DispatchUIButtonClicked(std::vector<std::string>& diagnostics) noexcept
    {
        for (std::size_t index = 0; index < m_components.size(); ++index)
        {
            if (m_componentFaulted[index]) continue;
            try { m_components[index]->OnUIButtonClicked(*this); }
            catch (const std::exception& exception) { FaultComponent(index, "OnUIButtonClicked", exception.what(), diagnostics); }
            catch (...) { FaultComponent(index, "OnUIButtonClicked", "unknown exception", diagnostics); }
        }
    }

    void DestroyComponents(std::vector<std::string>& diagnostics) noexcept
    {
        if (!m_componentsStarted) return;
        for (std::size_t index = m_components.size(); index > 0; --index)
        {
            const std::size_t componentIndex = index - 1;
            if (m_componentFaulted[componentIndex]) continue;
            try { m_components[componentIndex]->OnDestroy(*this); }
            catch (const std::exception& exception) { FaultComponent(componentIndex, "OnDestroy", exception.what(), diagnostics); }
            catch (...) { FaultComponent(componentIndex, "OnDestroy", "unknown exception", diagnostics); }
        }
        m_componentsStarted = false;
        std::fill(m_componentFaulted.begin(), m_componentFaulted.end(), false);
    }

    void FaultComponent(std::size_t index, const char* callback, const char* reason,
        std::vector<std::string>& diagnostics) noexcept
    {
        if (index >= m_components.size() || m_componentFaulted[index]) return;
        m_componentFaulted[index] = true;
        try
        {
            diagnostics.push_back("Entity \"" + m_name + "\" (" + std::to_string(m_id) +
                "), component[" + std::to_string(index) + "] faulted in " + callback +
                ": " + reason);
        }
        catch (...) {}
    }

    EntityId m_id = 0;
    EntityId m_parentId = 0;
    std::string m_name;
    Transform2D m_transform{};
    RenderComponent2D m_renderComponent{};
    MovementComponent2D m_movementComponent{};
    std::vector<std::unique_ptr<Component>> m_components;
    std::vector<bool> m_componentFaulted;
    bool m_componentsStarted = false;
    bool m_active = true;
};
} // namespace ember
