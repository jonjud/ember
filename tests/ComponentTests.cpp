#include "Engine/Scene/Scene.hpp"
#include "Engine/UI/UIComponents2D.hpp"
#include "Engine/Platform/InputMap.hpp"

#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace
{
int g_failures = 0;
void Check(bool condition, const char* description)
{
    if (!condition)
    {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
    else std::cout << "[PASS] " << description << '\n';
}

class InputAwareComponent final : public ember::Component
{
public:
    bool down = false, pressed = false, released = false;
    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<InputAwareComponent>(*this);
    }
    void OnUpdate(ember::Entity&, float, const ember::InputActionState& input) noexcept override
    {
        down = input.IsDown("Jump");
        pressed = input.WasPressed("Jump");
        released = input.WasReleased("Jump");
    }
};

class CounterComponent final : public ember::Component
{
public:
    int creates = 0;
    int updates = 0;
    int destroys = 0;
    int uiClicks = 0;
    float lastDelta = 0.0F;

    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<CounterComponent>(*this);
    }
    void OnCreate(ember::Entity&) noexcept override { ++creates; }
    void OnUpdate(ember::Entity&, float deltaSeconds) noexcept override
    {
        ++updates;
        lastDelta = deltaSeconds;
    }
    void OnDestroy(ember::Entity&) noexcept override { ++destroys; }
    void OnUIButtonClicked(ember::Entity&) noexcept override { ++uiClicks; }
};

class LifecycleReentrancyComponent final : public ember::Component
{
public:
    enum class Action { None, StopOnCreate, StopOnUpdate, ClearOnUpdate,
        RecursiveUpdateOnUpdate, RestartOnDestroy, ClearOnDestroy };
    ember::Scene* scene = nullptr;
    Action action = Action::None;
    int creates = 0;
    int updates = 0;
    int destroys = 0;

    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<LifecycleReentrancyComponent>(*this);
    }
    void OnCreate(ember::Entity&) noexcept override
    {
        ++creates;
        if (scene != nullptr && action == Action::StopOnCreate) scene->Stop();
    }
    void OnUpdate(ember::Entity&, float) noexcept override
    {
        ++updates;
        if (scene == nullptr) return;
        if (action == Action::StopOnUpdate) scene->Stop();
        else if (action == Action::ClearOnUpdate) scene->Clear();
        else if (action == Action::RecursiveUpdateOnUpdate) scene->Update(0.016F);
    }
    void OnDestroy(ember::Entity&) noexcept override
    {
        ++destroys;
        if (scene == nullptr) return;
        if (action == Action::RestartOnDestroy) scene->Start();
        else if (action == Action::ClearOnDestroy) scene->Clear();
    }
};

class LifecycleMutationGuardComponent final : public ember::Component
{
public:
    ember::Scene* scene = nullptr;
    bool createBlocked = false;
    bool updateBlocked = false;
    bool destroyBlocked = false;

    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<LifecycleMutationGuardComponent>(*this);
    }

    static bool VerifyBlocked(ember::Entity& entity, ember::Scene* scene)
    {
        if (entity.CanModifyComponents()) return false;
        bool addRejected = false, removeRejected = false, reserveRejected = false;
        bool createEntityRejected = scene == nullptr, destroyEntityRejected = scene == nullptr;
        try { (void)entity.AddComponent<CounterComponent>(); }
        catch (const std::logic_error&) { addRejected = true; }
        try { (void)entity.RemoveComponent<CounterComponent>(); }
        catch (const std::logic_error&) { removeRejected = true; }
        try { entity.ReserveComponentCapacity(128); }
        catch (const std::logic_error&) { reserveRejected = true; }
        if (scene != nullptr)
        {
            try { (void)scene->CreateEntity("Illegal callback entity"); }
            catch (const std::logic_error&) { createEntityRejected = true; }
            try { (void)scene->DestroyEntity(entity.GetId()); }
            catch (const std::logic_error&) { destroyEntityRejected = true; }
        }
        return addRejected && removeRejected && reserveRejected &&
            createEntityRejected && destroyEntityRejected;
    }

    void OnCreate(ember::Entity& entity) noexcept override
    {
        createBlocked = VerifyBlocked(entity, scene);
    }
    void OnUpdate(ember::Entity& entity, float) noexcept override
    {
        updateBlocked = VerifyBlocked(entity, scene);
    }
    void OnDestroy(ember::Entity& entity) noexcept override
    {
        destroyBlocked = VerifyBlocked(entity, scene);
    }
};

class ThrowingComponent final : public ember::Component
{
public:
    enum class Callback { None, Create, Update, Destroy, UIButtonClicked };
    Callback throwOn = Callback::None;
    int creates = 0;
    int updates = 0;
    int destroys = 0;
    int uiClicks = 0;
    bool throwUnknown = false;

    [[nodiscard]] std::unique_ptr<ember::Component> Clone() const override
    {
        return std::make_unique<ThrowingComponent>(*this);
    }
    void OnCreate(ember::Entity&) override { ++creates; ThrowIf(Callback::Create); }
    void OnUpdate(ember::Entity&, float) override { ++updates; ThrowIf(Callback::Update); }
    void OnDestroy(ember::Entity&) override { ++destroys; ThrowIf(Callback::Destroy); }
    void OnUIButtonClicked(ember::Entity&) override { ++uiClicks; ThrowIf(Callback::UIButtonClicked); }

private:
    void ThrowIf(Callback callback) const
    {
        if (throwOn != callback) return;
        if (throwUnknown) throw 42;
        throw std::runtime_error("intentional component callback failure");
    }
};
}

int main()
{
    std::cerr << "[TRACE] main entered\n" << std::flush;
    ember::Scene scene("Lifecycle Test");
    ember::Entity& active = scene.CreateEntity("Active");
    Check(!active.HasComponent<CounterComponent>(), "New entity has no counter component");
    Check(!active.RemoveComponent<CounterComponent>(), "Removing a missing component returns false");
    CounterComponent& activeCounter = active.AddComponent<CounterComponent>();
    Check(active.HasComponent<CounterComponent>(), "Entity reports an attached component");
    Check(active.GetComponent<CounterComponent>() == &activeCounter,
        "Entity retrieves a component by type");

    ember::Entity& inactive = scene.CreateEntity("Inactive");
    inactive.SetActive(false);
    inactive.AddComponent<CounterComponent>();

    ember::Entity& plainEntity = scene.CreateEntity("No Button");
    CounterComponent& plainCounter = plainEntity.AddComponent<CounterComponent>();

    Check(active.RemoveComponent<CounterComponent>(), "Entity removes a component before start");
    Check(!active.HasComponent<CounterComponent>(), "Removed component is no longer present");
    CounterComponent& counter = active.AddComponent<CounterComponent>();
    auto& activeButton = active.AddComponent<ember::UIButton2D>();

    Check(!scene.DispatchUIButtonClicked(active.GetId()),
        "UI click events are rejected before the Scene starts");
    std::cerr << "[TRACE] before lifecycle Scene::Start\n" << std::flush;
    scene.Start();
    std::cerr << "[TRACE] after first lifecycle Scene::Start\n" << std::flush;
    scene.Start();
    Check(scene.IsStarted(), "Scene enters the started state");
    Check(counter.creates == 1, "OnCreate runs once when the scene starts");
    Check(inactive.GetComponent<CounterComponent>()->creates == 1,
        "OnCreate runs for components on inactive entities");
    Check(scene.DispatchUIButtonClicked(active.GetId()) && counter.uiClicks == 1,
        "Scene dispatches a UI click to components on an active Button Entity");
    Check(!scene.DispatchUIButtonClicked(plainEntity.GetId()) && plainCounter.uiClicks == 0,
        "Scene rejects UI click dispatch to an active Entity without a Button");
    activeButton.interactable = false;
    Check(!scene.DispatchUIButtonClicked(active.GetId()) && counter.uiClicks == 1,
        "Scene rejects UI clicks for non-interactable Buttons");
    activeButton.interactable = true;
    activeButton.enabled = false;
    Check(!scene.DispatchUIButtonClicked(active.GetId()) && counter.uiClicks == 1,
        "Scene rejects UI clicks for disabled Buttons");
    activeButton.enabled = true;
    Check(!scene.DispatchUIButtonClicked(inactive.GetId()) &&
        inactive.GetComponent<CounterComponent>()->uiClicks == 0,
        "UI clicks are not dispatched to inactive Entities");
    Check(!scene.DispatchUIButtonClicked(999999),
        "UI click dispatch rejects an unknown Entity ID");

    bool addRejected = false;
    bool removeRejected = false;
    bool destroyRejected = false;
    try { active.AddComponent<CounterComponent>(); }
    catch (const std::logic_error&) { addRejected = true; }
    try { (void)active.RemoveComponent<CounterComponent>(); }
    catch (const std::logic_error&) { removeRejected = true; }
    try { (void)scene.DestroyEntity(active.GetId()); }
    catch (const std::logic_error&) { destroyRejected = true; }
    Check(addRejected && removeRejected && destroyRejected,
        "Scene and component structure is locked while running");

    std::cerr << "[TRACE] before lifecycle Scene::Update\n" << std::flush;
    scene.Update(0.25F);
    std::cerr << "[TRACE] after first lifecycle Scene::Update\n" << std::flush;
    scene.Update(-1.0F);
    Check(counter.updates == 2, "OnUpdate runs for active entities only");
    Check(std::fabs(counter.lastDelta) < 0.0001F,
        "Negative delta time is clamped to zero");
    Check(inactive.GetComponent<CounterComponent>()->updates == 0,
        "Inactive entities do not receive OnUpdate");

    std::cerr << "[TRACE] before lifecycle Scene::Stop\n" << std::flush;
    scene.Stop();
    std::cerr << "[TRACE] after first lifecycle Scene::Stop\n" << std::flush;
    scene.Stop();
    Check(!scene.DispatchUIButtonClicked(active.GetId()),
        "UI click events are rejected after the Scene stops");
    Check(counter.destroys == 1, "OnDestroy runs once when the scene stops");
    Check(inactive.GetComponent<CounterComponent>()->destroys == 1,
        "OnDestroy runs for inactive entities too");

    std::cerr << "[TRACE] before Scene::Clone\n" << std::flush;
    ember::Scene clone = scene.Clone();
    std::cerr << "[TRACE] after Scene::Clone\n" << std::flush;
    const auto* clonedCounter = clone.FindEntity(active.GetId())->GetComponent<CounterComponent>();
    Check(clonedCounter != nullptr && clonedCounter != &counter,
        "Scene clone creates independent component instances");
    Check(clonedCounter != nullptr && clonedCounter->creates == 1 &&
          clonedCounter->updates == 2 && clonedCounter->destroys == 1 &&
          clonedCounter->uiClicks == 1,
        "Scene clone preserves component state");

    std::cerr << "[TRACE] before restarted Scene::Start\n" << std::flush;
    scene.Start();
    std::cerr << "[TRACE] after restarted Scene::Start\n" << std::flush;
    Check(counter.creates == 2, "A stopped scene can be started again");
    scene.Stop();
    Check(counter.destroys == 2, "OnDestroy runs when a restarted scene stops");
    const ember::EntityId activeId = active.GetId();
    Check(scene.DestroyEntity(activeId), "Stopped scene can destroy an entity");
    Check(scene.FindEntity(activeId) == nullptr, "Destroyed entity is removed from the scene");
    Check(clone.FindEntity(activeId)->GetComponent<CounterComponent>()->destroys == 1,
        "Cloned scene lifecycle remains independent");
    scene.Stop();

    ember::Scene callbackScene("Lifecycle Mutation Guards");
    auto& callbackEntity = callbackScene.CreateEntity("Callback Guard");
    callbackEntity.AddComponent<CounterComponent>();
    auto& mutationGuard = callbackEntity.AddComponent<LifecycleMutationGuardComponent>();
    mutationGuard.scene = &callbackScene;
    callbackScene.Start();
    callbackScene.Update(0.016F);
    callbackScene.Stop();
    Check(mutationGuard.createBlocked && mutationGuard.updateBlocked &&
          mutationGuard.destroyBlocked,
        "OnCreate, OnUpdate and OnDestroy reject structural Entity and Component mutations");
    Check(callbackEntity.GetComponents().size() == 2,
        "Lifecycle mutation attempts leave component ownership and Scene membership unchanged");

    ember::Scene stopDuringCreate("Stop During OnCreate");
    auto& createEntity = stopDuringCreate.CreateEntity("Create callback");
    auto& createStopper = createEntity.AddComponent<LifecycleReentrancyComponent>();
    createStopper.scene = &stopDuringCreate;
    createStopper.action = LifecycleReentrancyComponent::Action::StopOnCreate;
    auto& createCounter = createEntity.AddComponent<CounterComponent>();
    auto& neverStartedEntity = stopDuringCreate.CreateEntity("Not started");
    auto& neverStartedCounter = neverStartedEntity.AddComponent<CounterComponent>();
    stopDuringCreate.Start();
    Check(!stopDuringCreate.IsStarted() && createStopper.creates == 1 &&
          createStopper.destroys == 1 && createCounter.creates == 1 &&
          createCounter.destroys == 1 && neverStartedCounter.creates == 0,
        "Stop requested from OnCreate is deferred until the current Entity lifecycle completes");

    ember::Scene stopDuringUpdate("Stop During OnUpdate");
    auto& updateEntity = stopDuringUpdate.CreateEntity("Update callback");
    auto& updateStopper = updateEntity.AddComponent<LifecycleReentrancyComponent>();
    updateStopper.scene = &stopDuringUpdate;
    updateStopper.action = LifecycleReentrancyComponent::Action::StopOnUpdate;
    auto& updateCounter = updateEntity.AddComponent<CounterComponent>();
    auto& skippedUpdateEntity = stopDuringUpdate.CreateEntity("Skipped update");
    auto& skippedUpdateCounter = skippedUpdateEntity.AddComponent<CounterComponent>();
    stopDuringUpdate.Start();
    stopDuringUpdate.Update(0.016F);
    Check(!stopDuringUpdate.IsStarted() && updateStopper.updates == 1 &&
          updateCounter.updates == 1 && skippedUpdateCounter.updates == 0 &&
          updateStopper.destroys == 1 && updateCounter.destroys == 1 &&
          skippedUpdateCounter.destroys == 1,
        "Stop requested from OnUpdate is deferred until the current Entity update completes");

    ember::Scene recursiveUpdateScene("Recursive Update Guard");
    auto& recursiveEntity = recursiveUpdateScene.CreateEntity("Recursive callback");
    auto& recursiveUpdater = recursiveEntity.AddComponent<LifecycleReentrancyComponent>();
    recursiveUpdater.scene = &recursiveUpdateScene;
    recursiveUpdater.action = LifecycleReentrancyComponent::Action::RecursiveUpdateOnUpdate;
    recursiveUpdateScene.Start();
    recursiveUpdateScene.Update(0.016F);
    Check(recursiveUpdater.updates == 1 && recursiveUpdateScene.IsStarted(),
        "Recursive Scene::Update from a lifecycle callback is ignored");
    recursiveUpdater.action = LifecycleReentrancyComponent::Action::RestartOnDestroy;
    recursiveUpdateScene.Stop();
    Check(!recursiveUpdateScene.IsStarted() && recursiveUpdater.destroys == 1,
        "Scene::Start requested from OnDestroy cannot restart a Scene during teardown");

    ember::Scene clearDuringUpdate("Clear During OnUpdate");
    auto& clearUpdateEntity = clearDuringUpdate.CreateEntity("Clear callback");
    auto& clearUpdateComponent = clearUpdateEntity.AddComponent<LifecycleReentrancyComponent>();
    clearUpdateComponent.scene = &clearDuringUpdate;
    clearUpdateComponent.action = LifecycleReentrancyComponent::Action::ClearOnUpdate;
    clearDuringUpdate.Start();
    clearDuringUpdate.Update(0.016F);
    Check(!clearDuringUpdate.IsStarted() && clearDuringUpdate.IsEmpty(),
        "Scene::Clear requested from OnUpdate is deferred until iteration and teardown finish");

    ember::Scene clearDuringDestroy("Clear During OnDestroy");
    auto& clearDestroyEntity = clearDuringDestroy.CreateEntity("Destroy callback");
    auto& clearDestroyComponent = clearDestroyEntity.AddComponent<LifecycleReentrancyComponent>();
    clearDestroyComponent.scene = &clearDuringDestroy;
    clearDestroyComponent.action = LifecycleReentrancyComponent::Action::ClearOnDestroy;
    clearDuringDestroy.Start();
    clearDuringDestroy.Stop();
    Check(!clearDuringDestroy.IsStarted() && clearDuringDestroy.IsEmpty(),
        "Scene::Clear requested from OnDestroy is deferred until teardown finishes");

    ember::Scene inputScene("Input Action Runtime");
    auto& inputEntity = inputScene.CreateEntity("Input Consumer");
    auto& inputConsumer = inputEntity.AddComponent<InputAwareComponent>();
    std::cerr << "[TRACE] before inputScene.Start\\n" << std::flush;
    inputScene.Start();
    std::cerr << "[TRACE] after inputScene.Start\\n" << std::flush;
    ember::InputMap inputMap;
    std::cerr << "[TRACE] before BindAction\\n" << std::flush;
    (void)inputMap.BindAction("Jump", SDL_SCANCODE_SPACE);
    std::cerr << "[TRACE] after BindAction\\n" << std::flush;
    std::cerr << "[TRACE] before first InputMap Update\\n" << std::flush;
    inputMap.Update({SDL_SCANCODE_SPACE});
    std::cerr << "[TRACE] after first InputMap Update\\n" << std::flush;
    std::cerr << "[TRACE] before Scene Update pressed\\n" << std::flush;
    inputScene.Update(0.016F, inputMap.GetActionState());
    std::cerr << "[TRACE] after Scene Update pressed\\n" << std::flush;
    Check(inputConsumer.down && inputConsumer.pressed && !inputConsumer.released,
        "Scene forwards a newly pressed action to gameplay Components");
    inputMap.Update({SDL_SCANCODE_SPACE});
    inputScene.Update(0.016F, inputMap.GetActionState());
    Check(inputConsumer.down && !inputConsumer.pressed && !inputConsumer.released,
        "Scene forwards held action state without repeating the pressed edge");
    std::cerr << "[TRACE] before empty InputMap Update\\n" << std::flush;
    inputMap.Update({});
    std::cerr << "[TRACE] after empty InputMap Update\\n" << std::flush;
    inputScene.Update(0.016F, inputMap.GetActionState());
    Check(!inputConsumer.down && !inputConsumer.pressed && inputConsumer.released,
        "Scene forwards released action edges to gameplay Components");
    std::cerr << "[TRACE] before inputScene.Stop\\n" << std::flush;
    inputScene.Stop();
    std::cerr << "[TRACE] after inputScene.Stop\\n" << std::flush;


    ember::Scene createFaultScene("Component OnCreate Exception");
    ember::Logger createFaultLogger;
    createFaultScene.SetLogger(&createFaultLogger);
    auto& createFaultEntity = createFaultScene.CreateEntity("Create fault");
    auto& createFault = createFaultEntity.AddComponent<ThrowingComponent>();
    createFault.throwOn = ThrowingComponent::Callback::Create;
    auto& createFaultPeer = createFaultEntity.AddComponent<CounterComponent>();
    createFaultScene.Start();
    createFaultScene.Update(0.016F);
    createFaultScene.Stop();
    Check(!createFaultScene.IsStarted() && createFault.creates == 1 &&
          createFault.updates == 0 && createFault.destroys == 0 &&
          createFaultPeer.creates == 1 && createFaultPeer.updates == 1 &&
          createFaultPeer.destroys == 1,
        "A throwing OnCreate faults only its Component and does not stop other callbacks");
    Check(createFaultScene.GetComponentDiagnostics().size() == 1 &&
          createFaultScene.GetComponentDiagnostics().front().find("OnCreate") != std::string::npos &&
          createFaultLogger.Size() > 0,
        "OnCreate exceptions produce Component diagnostics and are logged");
    createFaultScene.Start();
    createFaultScene.Stop();
    Check(createFault.creates == 2 && createFaultScene.GetComponentDiagnostics().size() == 1,
        "A Component fault is reset for the next Scene run");

    ember::Scene updateFaultScene("Component OnUpdate Exception");
    auto& updateFaultEntity = updateFaultScene.CreateEntity("Update fault");
    auto& updateFault = updateFaultEntity.AddComponent<ThrowingComponent>();
    updateFault.throwOn = ThrowingComponent::Callback::Update;
    auto& updateFaultPeer = updateFaultEntity.AddComponent<CounterComponent>();
    updateFaultScene.Start();
    updateFaultScene.Update(0.016F);
    updateFaultScene.Update(0.016F);
    updateFaultScene.Stop();
    Check(updateFault.updates == 1 && updateFault.destroys == 0 &&
          updateFaultPeer.updates == 2 && updateFaultPeer.destroys == 1,
        "A throwing OnUpdate is disabled for the rest of the run while peers continue");
    Check(updateFaultScene.GetComponentDiagnostics().size() == 1 &&
          updateFaultScene.GetComponentDiagnostics().front().find("OnUpdate") != std::string::npos,
        "OnUpdate exceptions are exposed through Component diagnostics");

    ember::Scene unknownFaultScene("Non-standard Component Exception");
    auto& unknownFaultEntity = unknownFaultScene.CreateEntity("Unknown fault");
    auto& unknownFault = unknownFaultEntity.AddComponent<ThrowingComponent>();
    unknownFault.throwOn = ThrowingComponent::Callback::Update;
    unknownFault.throwUnknown = true;
    auto& unknownFaultPeer = unknownFaultEntity.AddComponent<CounterComponent>();
    unknownFaultScene.Start();
    unknownFaultScene.Update(0.016F);
    unknownFaultScene.Update(0.016F);
    unknownFaultScene.Stop();
    Check(unknownFault.updates == 1 && unknownFaultPeer.updates == 2 &&
          unknownFaultScene.GetComponentDiagnostics().size() == 1 &&
          unknownFaultScene.GetComponentDiagnostics().front().find("unknown exception") != std::string::npos,
        "Non-standard callback exceptions are contained and diagnosed");

    ember::Scene destroyFaultScene("Component OnDestroy Exception");
    auto& destroyFaultEntity = destroyFaultScene.CreateEntity("Destroy fault");
    auto& destroyFault = destroyFaultEntity.AddComponent<ThrowingComponent>();
    destroyFault.throwOn = ThrowingComponent::Callback::Destroy;
    auto& destroyFaultPeer = destroyFaultEntity.AddComponent<CounterComponent>();
    destroyFaultScene.Start();
    destroyFaultScene.Stop();
    Check(!destroyFaultScene.IsStarted() && destroyFault.destroys == 1 &&
          destroyFaultPeer.destroys == 1,
        "A throwing OnDestroy cannot prevent remaining Components from being destroyed");
    Check(destroyFaultScene.GetComponentDiagnostics().size() == 1 &&
          destroyFaultScene.GetComponentDiagnostics().front().find("OnDestroy") != std::string::npos,
        "OnDestroy exceptions are exposed through Component diagnostics");

    ember::Scene uiFaultScene("Component UI Callback Exception");
    auto& uiFaultEntity = uiFaultScene.CreateEntity("UI callback fault");
    auto& uiFault = uiFaultEntity.AddComponent<ThrowingComponent>();
    uiFault.throwOn = ThrowingComponent::Callback::UIButtonClicked;
    auto& uiFaultPeer = uiFaultEntity.AddComponent<CounterComponent>();
    (void)uiFaultEntity.AddComponent<ember::UIButton2D>();
    uiFaultScene.Start();
    const bool uiFaultDispatched = uiFaultScene.DispatchUIButtonClicked(uiFaultEntity.GetId());
    uiFaultScene.Update(0.016F);
    uiFaultScene.Stop();
    Check(uiFaultDispatched && uiFault.uiClicks == 1 && uiFault.updates == 0 &&
          uiFault.destroys == 0 && uiFaultPeer.uiClicks == 1 && uiFaultPeer.updates == 1 &&
          uiFaultPeer.destroys == 1,
        "A throwing UI callback faults only its Component without escaping Scene dispatch");
    Check(uiFaultScene.GetComponentDiagnostics().size() == 1 &&
          uiFaultScene.GetComponentDiagnostics().front().find("OnUIButtonClicked") != std::string::npos,
        "UI callback exceptions are exposed through Component diagnostics");

    if (g_failures != 0)
    {
        std::cerr << g_failures << " component test(s) failed.\n";
        return 1;
    }
    std::cout << "All component tests passed.\n";
    return 0;
}
