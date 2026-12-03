#include "Engine/Scripting/LuaScriptRuntime.hpp"

#include "Engine/Core/Logger.hpp"
#include "Engine/Scene/Entity.hpp"
#include "Engine/Scene/Scene.hpp"

extern "C"
{
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
}

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <limits>
#include <new>
#include <random>
#include <string>
#include <system_error>
#include <utility>

namespace ember
{
namespace
{
constexpr std::size_t kMaximumScriptBytes = 1024U * 1024U;
constexpr std::size_t kMaximumInstanceMemory = 16U * 1024U * 1024U;
constexpr std::size_t kInstructionBudget = 200'000U;
constexpr std::size_t kMaximumStringRepBytes = 1024U * 1024U;
constexpr int kInstructionHookInterval = 1'000;

bool Fail(std::string* error, const std::string& message)
{
    if (error != nullptr) *error = message;
    return false;
}

std::string LuaError(lua_State* state)
{
    const char* message = lua_tostring(state, -1);
    return message != nullptr ? std::string(message) : std::string("Unknown Lua error.");
}

void ParseLuaDiagnosticLocation(const std::string& message, std::string_view source,
    std::size_t* line, std::size_t* column)
{
    std::size_t parsedLine = 0;
    const std::size_t locationEnd = message.find(": ");
    if (locationEnd != std::string::npos && locationEnd > 0)
    {
        const std::size_t separator = message.rfind(':', locationEnd - 1);
        if (separator != std::string::npos && separator + 1 < locationEnd)
        {
            try
            {
                parsedLine = static_cast<std::size_t>(
                    std::stoull(message.substr(separator + 1, locationEnd - separator - 1)));
            }
            catch (...)
            {
                parsedLine = 0;
            }
        }
    }

    std::size_t parsedColumn = 1;
    if (parsedLine > 0)
    {
        std::size_t lineStart = 0;
        for (std::size_t current = 1; current < parsedLine; ++current)
        {
            const std::size_t newline = source.find('\n', lineStart);
            if (newline == std::string_view::npos)
            {
                lineStart = source.size();
                break;
            }
            lineStart = newline + 1;
        }
        const std::size_t lineEnd = source.find('\n', lineStart);
        const std::string_view sourceLine = source.substr(lineStart,
            (lineEnd == std::string_view::npos ? source.size() : lineEnd) - lineStart);
        const std::size_t near = message.rfind("near ");
        if (near != std::string::npos)
        {
            std::string token = message.substr(near + 5);
            if (!token.empty() && token.front() == '\'')
            {
                token.erase(token.begin());
                const std::size_t quote = token.find('\'');
                if (quote != std::string::npos) token.resize(quote);
            }
            else
            {
                const std::size_t end = token.find_first_of(" .");
                if (end != std::string::npos) token.resize(end);
            }
            if (token == "<eof>")
                parsedColumn = sourceLine.size() + 1;
            else if (!token.empty())
            {
                const std::size_t tokenPosition = sourceLine.rfind(token);
                parsedColumn = tokenPosition == std::string_view::npos
                    ? 1 : tokenPosition + 1;
            }
        }
    }
    if (line != nullptr) *line = parsedLine;
    if (column != nullptr) *column = parsedColumn;
}

void OpenSafeLibrary(lua_State* state, const char* name, lua_CFunction openFunction)
{
    luaL_requiref(state, name, openFunction, 1);
    lua_pop(state, 1);
}
}

struct LuaScriptRuntime::Instance
{
    lua_State* state = nullptr;
    Entity* owner = nullptr;
    Scene* scene = nullptr;
    Logger* logger = nullptr;
    const InputActionState* input = nullptr;
    bool legacyColonWarningIssued = false;
    std::size_t memoryUsed = 0;
    std::size_t instructionsRemaining = kInstructionBudget;
    bool instructionBudgetExceeded = false;
    int originalPCallRef = LUA_NOREF;
    int originalXPCallRef = LUA_NOREF;
    int originalLoadRef = LUA_NOREF;
    int originalSetMetatableRef = LUA_NOREF;
    int originalStringRepRef = LUA_NOREF;

    static void* Allocate(void* userData, void* pointer, std::size_t oldSize, std::size_t newSize)
    {
        auto* instance = static_cast<Instance*>(userData);
        const std::size_t trackedOldSize = pointer != nullptr
            ? std::min(oldSize, instance->memoryUsed) : 0U;
        const std::size_t retainedSize = instance->memoryUsed - trackedOldSize;

        if (newSize == 0)
        {
            std::free(pointer);
            instance->memoryUsed = retainedSize;
            return nullptr;
        }
        if (newSize > kMaximumInstanceMemory - retainedSize)
            return nullptr;

        void* result = std::realloc(pointer, newSize);
        if (result != nullptr)
            instance->memoryUsed = retainedSize + newSize;
        return result;
    }

    static Instance* FromUpvalue(lua_State* state)
    {
        return static_cast<Instance*>(lua_touserdata(state, lua_upvalueindex(1)));
    }

    static int Panic(lua_State*) noexcept
    {
        // Normal VM entry points are protected; never throw across Lua's C ABI.
        return 0;
    }

    static int ProtectedPCall(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr) return luaL_error(state, "Lua runtime context is unavailable.");
        lua_rawgeti(state, LUA_REGISTRYINDEX, instance->originalPCallRef);
        lua_rotate(state, 1, 1);
        (void)lua_pcall(state, lua_gettop(state) - 1, LUA_MULTRET, 0);
        if (instance->instructionBudgetExceeded)
        {
            lua_settop(state, 0);
            return luaL_error(state, "Script instruction budget exceeded.");
        }
        return lua_gettop(state);
    }

    static int ProtectedXPCall(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr) return luaL_error(state, "Lua runtime context is unavailable.");
        lua_rawgeti(state, LUA_REGISTRYINDEX, instance->originalXPCallRef);
        lua_rotate(state, 1, 1);
        (void)lua_pcall(state, lua_gettop(state) - 1, LUA_MULTRET, 0);
        if (instance->instructionBudgetExceeded)
        {
            lua_settop(state, 0);
            return luaL_error(state, "Script instruction budget exceeded.");
        }
        return lua_gettop(state);
    }

    static int TextOnlyLoad(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr) return luaL_error(state, "Lua runtime context is unavailable.");
        if (lua_gettop(state) < 3) lua_settop(state, 3);
        lua_pushliteral(state, "t");
        lua_replace(state, 3);
        lua_rawgeti(state, LUA_REGISTRYINDEX, instance->originalLoadRef);
        lua_rotate(state, 1, 1);
        const int argumentCount = lua_gettop(state) - 1;
        lua_call(state, argumentCount, LUA_MULTRET);
        return lua_gettop(state);
    }

    
    static int Traceback(lua_State* state)
    {
        const char* message = lua_tostring(state, 1);
        if (message == nullptr) message = "(non-string Lua error object)";
        luaL_traceback(state, state, message, 1);
        return 1;
    }

    static int LogWithLevel(lua_State* state, LogLevel level)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        std::size_t length = 0;
        const char* message = luaL_checklstring(state, 1, &length);
        if (instance != nullptr && instance->logger != nullptr)
            instance->logger->Log(level, "Script", std::string_view(message, length));
        return 0;
    }

    static int LogInfo(lua_State* state) { return LogWithLevel(state, LogLevel::Info); }
    static int LogWarn(lua_State* state) { return LogWithLevel(state, LogLevel::Warning); }
    static int LogError(lua_State* state) { return LogWithLevel(state, LogLevel::Error); }

    static int Print(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr || instance->logger == nullptr) return 0;
        try
        {
            std::string message;
            const int count = lua_gettop(state);
            for (int index = 1; index <= count; ++index)
            {
                if (index > 1) message.push_back('\t');
                std::size_t length = 0;
                const char* value = luaL_tolstring(state, index, &length);
                message.append(value, length);
                lua_pop(state, 1);
            }
            instance->logger->Info("Script", message);
            return 0;
        }
        catch (...)
        {
            return luaL_error(state, "Could not format print() arguments.");
        }
    }

    static bool IsLegacyColonCall(lua_State* state, Instance& instance)
    {
        const bool legacy = lua_istable(state, 1);
        if (legacy && !instance.legacyColonWarningIssued)
        {
            instance.legacyColonWarningIssued = true;
            if (instance.logger != nullptr)
                instance.logger->Warning("Script",
                    "Deprecated colon-style entity API used; migrate to dot-style calls before the next release.");
        }
        return legacy;
    }

    static void SetLogClosure(lua_State* state, const char* name,
        lua_CFunction function, Instance* instance)
    {
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, function, 1);
        lua_setfield(state, -2, name);
    }

    static int BoundedStringRep(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr) return luaL_error(state, "Lua runtime context is unavailable.");
        std::size_t valueLength = 0;
        (void)luaL_checklstring(state, 1, &valueLength);
        const lua_Integer count = luaL_checkinteger(state, 2);
        if (count < 0) return luaL_error(state, "string.rep count must not be negative.");
        std::size_t separatorLength = 0;
        (void)luaL_optlstring(state, 3, "", &separatorLength);
        const std::size_t repetitions = static_cast<std::size_t>(count);
        if (repetitions > kMaximumStringRepBytes + 1U)
            return luaL_error(state, "string.rep repetition count exceeds the 1 MiB work limit.");
        if (valueLength != 0 && repetitions > kMaximumStringRepBytes / valueLength)
            return luaL_error(state, "string.rep result exceeds the 1 MiB limit.");
        std::size_t total = valueLength * repetitions;
        if (repetitions > 1)
        {
            const std::size_t separators = repetitions - 1;
            if (separatorLength != 0 &&
                separators > (kMaximumStringRepBytes - total) / separatorLength)
                return luaL_error(state, "string.rep result exceeds the 1 MiB limit.");
            total += separatorLength * separators;
        }
        if (total > kMaximumStringRepBytes)
            return luaL_error(state, "string.rep result exceeds the 1 MiB limit.");
        lua_rawgeti(state, LUA_REGISTRYINDEX, instance->originalStringRepRef);
        lua_insert(state, 1);
        lua_call(state, lua_gettop(state) - 1, 1);
        return 1;
    }

    static int SafeSetMetatable(lua_State* state)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr)
            return luaL_error(state, "Lua runtime context is unavailable.");
        if (lua_istable(state, 2))
        {
            lua_pushliteral(state, "__gc");
            lua_rawget(state, 2);
            const bool hasFinalizer = !lua_isnil(state, -1);
            lua_pop(state, 1);
            if (hasFinalizer)
                return luaL_error(state, "Script metatables may not define __gc.");
        }
        lua_rawgeti(state, LUA_REGISTRYINDEX, instance->originalSetMetatableRef);
        lua_rotate(state, 1, 1);
        lua_call(state, lua_gettop(state) - 1, 1);
        return 1;
    }

    static int InitializeProtected(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr) return luaL_error(state, "Lua runtime context is unavailable.");
        OpenSafeLibrary(state, LUA_GNAME, luaopen_base);
        OpenSafeLibrary(state, LUA_TABLIBNAME, luaopen_table);
        OpenSafeLibrary(state, LUA_STRLIBNAME, luaopen_string);
        OpenSafeLibrary(state, LUA_MATHLIBNAME, luaopen_math);
        OpenSafeLibrary(state, LUA_UTF8LIBNAME, luaopen_utf8);

        lua_getglobal(state, "pcall");
        instance->originalPCallRef = luaL_ref(state, LUA_REGISTRYINDEX);
        lua_getglobal(state, "xpcall");
        instance->originalXPCallRef = luaL_ref(state, LUA_REGISTRYINDEX);
        lua_getglobal(state, "load");
        instance->originalLoadRef = luaL_ref(state, LUA_REGISTRYINDEX);
        lua_getglobal(state, "setmetatable");
        instance->originalSetMetatableRef = luaL_ref(state, LUA_REGISTRYINDEX);

        lua_pushnil(state);
        lua_setglobal(state, "dofile");
        lua_pushnil(state);
        lua_setglobal(state, "loadfile");
        lua_getglobal(state, "string");
        lua_pushnil(state);
        lua_setfield(state, -2, "dump");
        for (const char* name : {"find", "match", "gmatch", "gsub"})
        {
            lua_pushnil(state);
            lua_setfield(state, -2, name);
        }
        lua_getfield(state, -1, "rep");
        instance->originalStringRepRef = luaL_ref(state, LUA_REGISTRYINDEX);
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, BoundedStringRep, 1);
        lua_setfield(state, -2, "rep");
        lua_pop(state, 1);

        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, ProtectedPCall, 1);
        lua_setglobal(state, "pcall");
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, ProtectedXPCall, 1);
        lua_setglobal(state, "xpcall");
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, TextOnlyLoad, 1);
        lua_setglobal(state, "load");
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, SafeSetMetatable, 1);
        lua_setglobal(state, "setmetatable");

        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, Print, 1);
        lua_setglobal(state, "print");
        lua_newtable(state);
        SetLogClosure(state, "info", LogInfo, instance);
        SetLogClosure(state, "warn", LogWarn, instance);
        SetLogClosure(state, "error", LogError, instance);
        lua_setglobal(state, "log");
        RegisterHostApi(*instance);
        return 0;
    }

    static void InstructionHook(lua_State* state, lua_Debug*)
    {
        auto* instance = *static_cast<Instance**>(lua_getextraspace(state));
        if (instance == nullptr) return;
        if (instance->instructionsRemaining <= static_cast<std::size_t>(kInstructionHookInterval))
        {
            instance->instructionBudgetExceeded = true;
            luaL_error(state, "Script instruction budget exceeded.");
        }
        instance->instructionsRemaining -= static_cast<std::size_t>(kInstructionHookInterval);
    }

    static int GetName(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        (void)IsLegacyColonCall(state, *const_cast<Instance*>(instance));
        const std::string& name = instance->owner->GetName();
        lua_pushlstring(state, name.data(), name.size());
        return 1;
    }

    static int GetPosition(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        auto& mutableInstance = *const_cast<Instance*>(instance);
        const bool legacy = IsLegacyColonCall(state, mutableInstance);
        Vector2 position{};
        if (legacy)
            position = instance->owner->GetTransform().position;
        else
        {
            if (instance->scene == nullptr)
                return luaL_error(state, "Scene context is unavailable.");
            const auto world = instance->scene->GetWorldTransform(instance->owner->GetId());
            if (!world) return luaL_error(state, "Entity world transform is unavailable.");
            position = world->position;
        }
        lua_pushnumber(state, position.x);
        lua_pushnumber(state, position.y);
        return 2;
    }

    static int SetPosition(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        const bool legacy = IsLegacyColonCall(state, *instance);
        const int offset = legacy ? 1 : 0;
        const lua_Number x = luaL_checknumber(state, 1 + offset);
        const lua_Number y = luaL_checknumber(state, 2 + offset);
        if (!std::isfinite(x) || !std::isfinite(y))
            return luaL_error(state, "Entity position must contain finite numbers.");
        if (legacy)
            instance->owner->GetTransform().position = {
                static_cast<float>(x), static_cast<float>(y)};
        else
        {
            if (instance->scene == nullptr)
                return luaL_error(state, "Scene context is unavailable.");
            auto world = instance->scene->GetWorldTransform(instance->owner->GetId());
            if (!world) return luaL_error(state, "Entity world transform is unavailable.");
            world->position = {static_cast<float>(x), static_cast<float>(y)};
            if (!instance->scene->SetWorldTransform(instance->owner->GetId(), *world))
                return luaL_error(state, "Entity world position could not be set.");
        }
        return 0;
    }

    static int GetLocalPosition(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        const Vector2 position = instance->owner->GetTransform().position;
        lua_pushnumber(state, position.x);
        lua_pushnumber(state, position.y);
        return 2;
    }

    static int SetLocalPosition(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        const lua_Number x = luaL_checknumber(state, 1);
        const lua_Number y = luaL_checknumber(state, 2);
        if (!std::isfinite(x) || !std::isfinite(y))
            return luaL_error(state, "Entity local position must contain finite numbers.");
        instance->owner->GetTransform().position = {
            static_cast<float>(x), static_cast<float>(y)};
        return 0;
    }

    static int GetRotation(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        (void)IsLegacyColonCall(state, *const_cast<Instance*>(instance));
        lua_pushnumber(state, instance->owner->GetTransform().rotation);
        return 1;
    }

    static int SetRotation(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        const bool legacy = IsLegacyColonCall(state, *instance);
        const lua_Number rotation = luaL_checknumber(state, legacy ? 2 : 1);
        if (!std::isfinite(rotation))
            return luaL_error(state, "Entity rotation must be finite.");
        instance->owner->GetTransform().rotation = static_cast<float>(rotation);
        return 0;
    }

    static int GetScale(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        (void)IsLegacyColonCall(state, *const_cast<Instance*>(instance));
        const Vector2 scale = instance->owner->GetTransform().scale;
        lua_pushnumber(state, scale.x);
        lua_pushnumber(state, scale.y);
        return 2;
    }

    static int SetScale(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->owner == nullptr)
            return luaL_error(state, "Entity is no longer available.");
        const bool legacy = IsLegacyColonCall(state, *instance);
        const int offset = legacy ? 1 : 0;
        const lua_Number x = luaL_checknumber(state, 1 + offset);
        const lua_Number y = luaL_checknumber(state, 2 + offset);
        if (!std::isfinite(x) || !std::isfinite(y))
            return luaL_error(state, "Entity scale must contain finite numbers.");
        instance->owner->GetTransform().scale = {
            static_cast<float>(x), static_cast<float>(y)};
        return 0;
    }

    static int PhysicsRaycastClosest(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->scene == nullptr || !instance->scene->IsStarted())
            return luaL_error(state, "Physics Scene context is no longer active.");
        const lua_Number originX = luaL_checknumber(state, 1);
        const lua_Number originY = luaL_checknumber(state, 2);
        const lua_Number directionX = luaL_checknumber(state, 3);
        const lua_Number directionY = luaL_checknumber(state, 4);
        const lua_Number maxDistance = luaL_checknumber(state, 5);
        if (!std::isfinite(originX) || !std::isfinite(originY) ||
            !std::isfinite(directionX) || !std::isfinite(directionY) ||
            !std::isfinite(maxDistance) || maxDistance <= 0.0)
            return luaL_error(state, "Raycast arguments must be finite and max_distance must be positive.");
        const double directionLength = std::hypot(directionX, directionY);
        if (!std::isfinite(directionLength) || directionLength <= 1.0e-8)
            return luaL_error(state, "Raycast direction must be non-zero.");
        const double distanceX = directionX / directionLength * maxDistance;
        const double distanceY = directionY / directionLength * maxDistance;
        if (!std::isfinite(distanceX) || !std::isfinite(distanceY) ||
            std::abs(distanceX) > std::numeric_limits<float>::max() ||
            std::abs(distanceY) > std::numeric_limits<float>::max())
            return luaL_error(state, "Raycast translation is outside the supported range.");
        const auto hit = instance->scene->RaycastClosest(
            {static_cast<float>(originX), static_cast<float>(originY)},
            {static_cast<float>(distanceX), static_cast<float>(distanceY)});
        if (!hit) { lua_pushnil(state); return 1; }
        lua_createtable(state, 0, 6);
        lua_pushinteger(state, static_cast<lua_Integer>(hit->entity));
        lua_setfield(state, -2, "entity_id");
        lua_pushnumber(state, hit->point.x);
        lua_setfield(state, -2, "point_x");
        lua_pushnumber(state, hit->point.y);
        lua_setfield(state, -2, "point_y");
        lua_pushnumber(state, hit->normal.x);
        lua_setfield(state, -2, "normal_x");
        lua_pushnumber(state, hit->normal.y);
        lua_setfield(state, -2, "normal_y");
        lua_pushnumber(state, hit->fraction);
        lua_setfield(state, -2, "fraction");
        return 1;
    }

    static int PhysicsOverlapAABB(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        if (instance == nullptr || instance->scene == nullptr || !instance->scene->IsStarted())
            return luaL_error(state, "Physics Scene context is no longer active.");
        const lua_Number minX = luaL_checknumber(state, 1);
        const lua_Number minY = luaL_checknumber(state, 2);
        const lua_Number maxX = luaL_checknumber(state, 3);
        const lua_Number maxY = luaL_checknumber(state, 4);
        if (!std::isfinite(minX) || !std::isfinite(minY) ||
            !std::isfinite(maxX) || !std::isfinite(maxY) ||
            minX > maxX || minY > maxY)
            return luaL_error(state, "AABB bounds must be finite and min must not exceed max.");
        if (std::abs(minX) > std::numeric_limits<float>::max() ||
            std::abs(minY) > std::numeric_limits<float>::max() ||
            std::abs(maxX) > std::numeric_limits<float>::max() ||
            std::abs(maxY) > std::numeric_limits<float>::max())
            return luaL_error(state, "AABB bounds are outside the supported range.");
        const auto entities = instance->scene->OverlapAABB(
            {static_cast<float>(minX), static_cast<float>(minY)},
            {static_cast<float>(maxX), static_cast<float>(maxY)});
        lua_createtable(state, static_cast<int>(entities.size()), 0);
        lua_Integer index = 1;
        for (const EntityId entityId : entities)
        {
            lua_pushinteger(state, static_cast<lua_Integer>(entityId));
            lua_rawseti(state, -2, index++);
        }
        return 1;
    }

    static int AudioPlay(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const bool played = instance != nullptr && instance->owner != nullptr &&
            instance->scene != nullptr && instance->scene->IsStarted() &&
            instance->scene->PlayAudioSource(instance->owner->GetId());
        lua_pushboolean(state, played);
        return 1;
    }

    static int AudioStop(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const bool stopped = instance != nullptr && instance->owner != nullptr &&
            instance->scene != nullptr && instance->scene->IsStarted() &&
            instance->scene->StopAudioSource(instance->owner->GetId());
        lua_pushboolean(state, stopped);
        return 1;
    }

    static int AudioIsPlaying(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const bool playing = instance != nullptr && instance->owner != nullptr &&
            instance->scene != nullptr && instance->scene->IsStarted() &&
            instance->scene->IsAudioSourcePlaying(instance->owner->GetId());
        lua_pushboolean(state, playing);
        return 1;
    }

    static int InputIsDown(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const char* action = luaL_checkstring(state, 1);
        lua_pushboolean(state, instance != nullptr && instance->input != nullptr &&
            instance->input->IsDown(action));
        return 1;
    }

    static int InputWasPressed(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const char* action = luaL_checkstring(state, 1);
        lua_pushboolean(state, instance != nullptr && instance->input != nullptr &&
            instance->input->WasPressed(action));
        return 1;
    }

    static int InputWasReleased(lua_State* state)
    {
        const auto* instance = FromUpvalue(state);
        const char* action = luaL_checkstring(state, 1);
        lua_pushboolean(state, instance != nullptr && instance->input != nullptr &&
            instance->input->WasReleased(action));
        return 1;
    }

    static void SetEntityClosure(lua_State* state, const char* name,
        lua_CFunction function, Instance* instance, EntityId entityId)
    {
        lua_pushlightuserdata(state, instance);
        lua_pushinteger(state, static_cast<lua_Integer>(entityId));
        lua_pushcclosure(state, function, 2);
        lua_setfield(state, -2, name);
    }

    static void PushEntityFacade(lua_State* state, Instance* instance, EntityId entityId)
    {
        lua_newtable(state);
        lua_pushinteger(state, static_cast<lua_Integer>(entityId));
        lua_setfield(state, -2, "id");
        SetEntityClosure(state, "get_name", FacadeGetName, instance, entityId);
        SetEntityClosure(state, "get_parent", FacadeGetParent, instance, entityId);
        SetEntityClosure(state, "get_child_count", FacadeGetChildCount, instance, entityId);
        SetEntityClosure(state, "get_child", FacadeGetChild, instance, entityId);
    }

    static Entity* ResolveFacadeEntity(lua_State* state, Instance*& instance)
    {
        instance = static_cast<Instance*>(lua_touserdata(state, lua_upvalueindex(1)));
        const lua_Integer rawId = lua_tointeger(state, lua_upvalueindex(2));
        if (instance == nullptr || instance->scene == nullptr || !instance->scene->IsStarted())
        {
            luaL_error(state, "Entity facade Scene is no longer active.");
            return nullptr;
        }
        Entity* entity = rawId > 0
            ? instance->scene->FindEntity(static_cast<EntityId>(rawId)) : nullptr;
        if (entity == nullptr)
        {
            luaL_error(state, "Entity referenced by this facade no longer exists.");
            return nullptr;
        }
        return entity;
    }

    static int FacadeGetName(lua_State* state)
    {
        Instance* instance = nullptr;
        Entity* entity = ResolveFacadeEntity(state, instance);
        (void)instance;
        const std::string& name = entity->GetName();
        lua_pushlstring(state, name.data(), name.size());
        return 1;
    }

    static int FacadeGetParent(lua_State* state)
    {
        Instance* instance = nullptr;
        Entity* entity = ResolveFacadeEntity(state, instance);
        const EntityId parentId = entity->GetParentId();
        if (parentId == 0) { lua_pushnil(state); return 1; }
        if (instance->scene->FindEntity(parentId) == nullptr)
        {
            luaL_error(state, "Parent Entity referenced by this facade no longer exists.");
            return 0;
        }
        PushEntityFacade(state, instance, parentId);
        return 1;
    }

    static int FacadeGetChildCount(lua_State* state)
    {
        Instance* instance = nullptr;
        Entity* entity = ResolveFacadeEntity(state, instance);
        const auto children = instance->scene->GetChildren(entity->GetId());
        lua_pushinteger(state, static_cast<lua_Integer>(children.size()));
        return 1;
    }

    static int FacadeGetChild(lua_State* state)
    {
        Instance* instance = nullptr;
        Entity* entity = ResolveFacadeEntity(state, instance);
        const lua_Integer index = luaL_checkinteger(state, 1);
        if (index < 1) { lua_pushnil(state); return 1; }
        const auto children = instance->scene->GetChildren(entity->GetId());
        if (static_cast<unsigned long long>(index) > children.size())
        {
            lua_pushnil(state);
            return 1;
        }
        PushEntityFacade(state, instance, children[static_cast<std::size_t>(index - 1)]);
        return 1;
    }

    static int SceneFindEntity(lua_State* state)
    {
        auto* instance = FromUpvalue(state);
        const lua_Integer rawId = luaL_checkinteger(state, 1);
        if (instance == nullptr || instance->scene == nullptr || !instance->scene->IsStarted())
            return luaL_error(state, "Scene context is no longer active.");
        if (rawId <= 0 || instance->scene->FindEntity(static_cast<EntityId>(rawId)) == nullptr)
        {
            lua_pushnil(state);
            return 1;
        }
        PushEntityFacade(state, instance, static_cast<EntityId>(rawId));
        return 1;
    }

    static void SetClosure(lua_State* state, const char* name, lua_CFunction function,
        Instance* instance)
    {
        lua_pushlightuserdata(state, instance);
        lua_pushcclosure(state, function, 1);
        lua_setfield(state, -2, name);
    }

    static void RegisterHostApi(Instance& instance)
    {
        lua_State* state = instance.state;

        lua_newtable(state);
        lua_pushinteger(state, static_cast<lua_Integer>(instance.owner->GetId()));
        lua_setfield(state, -2, "id");
        const std::string& name = instance.owner->GetName();
        lua_pushlstring(state, name.data(), name.size());
        lua_setfield(state, -2, "name");
        SetClosure(state, "get_name", GetName, &instance);
        SetClosure(state, "get_position", GetPosition, &instance);
        SetClosure(state, "set_position", SetPosition, &instance);
        SetClosure(state, "get_local_position", GetLocalPosition, &instance);
        SetClosure(state, "set_local_position", SetLocalPosition, &instance);
        SetClosure(state, "get_rotation", GetRotation, &instance);
        SetClosure(state, "set_rotation", SetRotation, &instance);
        SetClosure(state, "get_scale", GetScale, &instance);
        SetClosure(state, "set_scale", SetScale, &instance);
        SetEntityClosure(state, "get_parent", FacadeGetParent, &instance, instance.owner->GetId());
        SetEntityClosure(state, "get_child_count", FacadeGetChildCount, &instance, instance.owner->GetId());
        SetEntityClosure(state, "get_child", FacadeGetChild, &instance, instance.owner->GetId());
        lua_setglobal(state, "entity");

        lua_newtable(state);
        SetClosure(state, "find_entity", SceneFindEntity, &instance);
        lua_setglobal(state, "scene");

        lua_newtable(state);
        lua_pushnumber(state, 0.0);
        lua_setfield(state, -2, "delta_seconds");
        lua_pushnumber(state, 0.0);
        lua_setfield(state, -2, "elapsed_seconds");
        lua_setglobal(state, "time");

        lua_newtable(state);
        SetClosure(state, "raycast_closest", PhysicsRaycastClosest, &instance);
        SetClosure(state, "overlap_aabb", PhysicsOverlapAABB, &instance);
        lua_setglobal(state, "physics");

        lua_newtable(state);
        SetClosure(state, "play", AudioPlay, &instance);
        SetClosure(state, "stop", AudioStop, &instance);
        SetClosure(state, "is_playing", AudioIsPlaying, &instance);
        lua_setglobal(state, "audio");

        lua_newtable(state);
        SetClosure(state, "is_down", InputIsDown, &instance);
        SetClosure(state, "was_pressed", InputWasPressed, &instance);
        SetClosure(state, "was_released", InputWasReleased, &instance);
        lua_setglobal(state, "input");
    }
};

LuaScriptRuntime::LuaScriptRuntime(const AssetRegistry& assets)
    : m_assets(assets)
{
}

LuaScriptRuntime::~LuaScriptRuntime()
{
    Shutdown();
}

void LuaScriptRuntime::SetSceneContext(Scene* scene) noexcept
{
    m_scene = scene;
    for (auto& [id, instance] : m_instances)
    {
        (void)id;
        if (instance) instance->scene = scene;
    }
}

void LuaScriptRuntime::SetLogger(Logger* logger) noexcept
{
    m_logger = logger;
    for (auto& [id, instance] : m_instances)
    {
        (void)id;
        if (instance) instance->logger = logger;
    }
}

bool LuaScriptRuntime::ValidateSource(std::string_view source, std::string_view chunkName,
    std::string* error, std::size_t* errorLine, std::size_t* errorColumn)
{
    if (errorLine != nullptr) *errorLine = 0;
    if (errorColumn != nullptr) *errorColumn = 0;
    if (source.size() > kMaximumScriptBytes)
        return Fail(error, "Script source exceeds the 1 MiB validation limit.");

    Instance validator;
    const unsigned hashSeed = std::random_device{}();
    lua_State* state = lua_newstate(&Instance::Allocate, &validator, hashSeed);
    if (state == nullptr)
        return Fail(error, "Lua could not allocate a validation VM within its memory budget.");

    const std::string chunkNameString(chunkName);
    const int result = luaL_loadbufferx(state, source.data(), source.size(),
        chunkNameString.c_str(), "t");
    if (result != LUA_OK)
    {
        const std::string message = LuaError(state);
        ParseLuaDiagnosticLocation(message, source, errorLine, errorColumn);
        lua_close(state);
        return Fail(error, message);
    }

    lua_close(state);
    if (error != nullptr) error->clear();
    return true;
}

bool LuaScriptRuntime::Initialize(std::string* error)
{
    if (m_initialized)
    {
        if (error != nullptr) error->clear();
        return true;
    }
    m_instances.clear();
    m_nextHandle = 1;
    m_initialized = true;
    if (error != nullptr) error->clear();
    return true;
}

void LuaScriptRuntime::Shutdown() noexcept
{
    for (auto& [id, instance] : m_instances)
    {
        (void)id;
        if (instance && instance->state != nullptr)
        {
            lua_close(instance->state);
            instance->state = nullptr;
        }
    }
    m_instances.clear();
    m_initialized = false;
}

std::optional<ScriptInstanceHandle> LuaScriptRuntime::CreateInstance(
    const ScriptComponent& component, Entity& owner, std::string* error)
{
    if (!m_initialized)
    {
        Fail(error, "LuaScriptRuntime has not been initialized.");
        return std::nullopt;
    }
    if (!component.IsConfigurationValid() || component.scriptAssetId.empty())
    {
        Fail(error, "ScriptComponent has an invalid or empty Script asset ID.");
        return std::nullopt;
    }

    const AssetMetadata* metadata = m_assets.Find(component.scriptAssetId);
    if (metadata == nullptr || metadata->type != AssetType::Script)
    {
        Fail(error, "Script asset ID was not found or does not refer to a Script asset.");
        return std::nullopt;
    }
    if (metadata->scriptLanguage != "lua")
    {
        Fail(error, "Lua backend only executes Script assets tagged with language 'lua'.");
        return std::nullopt;
    }
    const auto sourcePath = m_assets.GetDirectory().Resolve(metadata->source);
    if (!sourcePath)
    {
        Fail(error, "Script asset source path is not safe.");
        return std::nullopt;
    }

    std::error_code filesystemError;
    const auto sourceSize = std::filesystem::file_size(*sourcePath, filesystemError);
    if (filesystemError || sourceSize > kMaximumScriptBytes)
    {
        Fail(error, "Script source is missing, unreadable or exceeds the 1 MiB source limit.");
        return std::nullopt;
    }
    const auto lastWriteTime = std::filesystem::last_write_time(*sourcePath, filesystemError);
    if (filesystemError)
    {
        Fail(error, "Script source modification time could not be read.");
        return std::nullopt;
    }

    const std::filesystem::path normalizedPath = sourcePath->lexically_normal();
    std::string sourceText;
    const auto cached = m_sourceCache.find(component.scriptAssetId);
    const bool cacheMatches = cached != m_sourceCache.end() &&
        cached->second.resolvedPath == normalizedPath &&
        cached->second.size == sourceSize &&
        cached->second.lastWriteTime == lastWriteTime;
    if (cacheMatches)
        sourceText = cached->second.text;
    else
    {
        std::ifstream source(*sourcePath, std::ios::binary);
        if (!source)
        {
            Fail(error, "Script source could not be opened.");
            return std::nullopt;
        }
        sourceText.resize(static_cast<std::size_t>(sourceSize));
        if (!sourceText.empty())
            source.read(sourceText.data(), static_cast<std::streamsize>(sourceText.size()));
        if (source.gcount() != static_cast<std::streamsize>(sourceText.size()) ||
            source.peek() != std::char_traits<char>::eof())
        {
            Fail(error, "Script source changed while it was being read.");
            return std::nullopt;
        }
        if (sourceText.find('\0') != std::string::npos)
        {
            Fail(error, "Script source contains a NUL byte and is not accepted as text.");
            return std::nullopt;
        }
        m_sourceCache[component.scriptAssetId] = {
            normalizedPath, sourceSize, lastWriteTime, sourceText};
    }

    auto instance = std::make_unique<Instance>();
    instance->owner = &owner;
    instance->scene = m_scene;
    instance->logger = m_logger;
    // Lua 5.5 uses this seed for internal hash randomization; avoid a fixed hash layout.
    const unsigned hashSeed = std::random_device{}();
    instance->state = lua_newstate(&Instance::Allocate, instance.get(), hashSeed);
    if (instance->state == nullptr)
    {
        Fail(error, "Lua could not create a VM within the per-script memory budget.");
        return std::nullopt;
    }
    *static_cast<Instance**>(lua_getextraspace(instance->state)) = instance.get();

    lua_atpanic(instance->state, &Instance::Panic);
    lua_pushlightuserdata(instance->state, instance.get());
    lua_pushcclosure(instance->state, &Instance::InitializeProtected, 1);
    if (lua_pcall(instance->state, 0, 0, 0) != LUA_OK)
    {
        const std::string message = LuaError(instance->state);
        lua_close(instance->state);
        instance->state = nullptr;
        Fail(error, "Lua VM initialization failed: " + message);
        return std::nullopt;
    }
    instance->instructionsRemaining = kInstructionBudget;
    instance->instructionBudgetExceeded = false;
    lua_sethook(instance->state, &Instance::InstructionHook, LUA_MASKCOUNT, kInstructionHookInterval);
    lua_pushcfunction(instance->state, Instance::Traceback);
    const int errorHandler = lua_gettop(instance->state);
    if (luaL_loadbufferx(instance->state, sourceText.data(), sourceText.size(),
            metadata->source.generic_string().c_str(), "t") != LUA_OK)
    {
        const std::string message = LuaError(instance->state);
        lua_close(instance->state);
        instance->state = nullptr;
        Fail(error, "Lua script compile failed (" + metadata->source.generic_string() + "): " + message);
        return std::nullopt;
    }
    if (lua_pcall(instance->state, 0, 0, errorHandler) != LUA_OK)
    {
        const std::string message = LuaError(instance->state);
        lua_close(instance->state);
        instance->state = nullptr;
        Fail(error, "Lua script load failed (" + metadata->source.generic_string() + "): " + message);
        return std::nullopt;
    }
    lua_remove(instance->state, errorHandler);
    lua_sethook(instance->state, nullptr, 0, 0);

    if (m_nextHandle == 0)
    {
        lua_close(instance->state);
        instance->state = nullptr;
        Fail(error, "Lua script instance handle space is exhausted.");
        return std::nullopt;
    }
    const ScriptInstanceHandle handle{m_nextHandle++};
    m_instances.emplace(handle.value, std::move(instance));
    if (error != nullptr) error->clear();
    return handle;
}

LuaScriptRuntime::Instance* LuaScriptRuntime::FindInstance(ScriptInstanceHandle handle) noexcept
{
    const auto it = m_instances.find(handle.value);
    return it != m_instances.end() ? it->second.get() : nullptr;
}

bool LuaScriptRuntime::CallCallback(
    Instance& instance, const char* callback, float deltaSeconds,
    const InputActionState* input, std::string* error)
{
    if (instance.state == nullptr) return Fail(error, "Lua VM is not available.");
    lua_State* state = instance.state;
    instance.input = input;
    instance.instructionsRemaining = kInstructionBudget;
    if (lua_getglobal(state, "time") != LUA_TTABLE)
    {
        lua_pop(state, 1);
        lua_newtable(state);
        lua_setglobal(state, "time");
        lua_getglobal(state, "time");
    }
    lua_pushnumber(state, deltaSeconds);
    lua_setfield(state, -2, "delta_seconds");
    lua_pushnumber(state, instance.scene != nullptr ? instance.scene->GetElapsedSeconds() : 0.0F);
    lua_setfield(state, -2, "elapsed_seconds");
    lua_pop(state, 1);
    instance.instructionBudgetExceeded = false;
    lua_sethook(state, &Instance::InstructionHook, LUA_MASKCOUNT, kInstructionHookInterval);

    lua_pushcfunction(state, Instance::Traceback);
    const int errorHandler = lua_gettop(state);
    // Resolve callbacks with a raw lookup so a script-defined _G metatable
    // cannot intercept lifecycle dispatch.
    lua_pushglobaltable(state);
    lua_pushstring(state, callback);
    lua_rawget(state, -2);
    lua_remove(state, -2);
    if (lua_isnil(state, -1))
    {
        lua_pop(state, 1);
        lua_remove(state, errorHandler);
        instance.input = nullptr;
        lua_sethook(state, nullptr, 0, 0);
        if (error != nullptr) error->clear();
        return true;
    }
    if (!lua_isfunction(state, -1))
    {
        lua_pop(state, 1);
        lua_remove(state, errorHandler);
        instance.input = nullptr;
        lua_sethook(state, nullptr, 0, 0);
        return Fail(error, std::string("Lua callback '") + callback + "' must be a function.");
    }

    int argumentCount = 0;
    if (std::string(callback) == "OnUpdate")
    {
        lua_pushnumber(state, deltaSeconds);
        argumentCount = 1;
    }
    const int result = lua_pcall(state, argumentCount, 0, errorHandler);
    instance.input = nullptr;
    lua_sethook(state, nullptr, 0, 0);
    if (result != LUA_OK)
    {
        const std::string message = LuaError(state);
        lua_pop(state, 1);
        lua_remove(state, errorHandler);
        return Fail(error, std::string("Lua ") + callback + " failed: " + message);
    }
    lua_remove(state, errorHandler);
    if (error != nullptr) error->clear();
    return true;
}

bool LuaScriptRuntime::InvokeOnCreate(
    ScriptInstanceHandle handle, Entity& owner, std::string* error)
{
    Instance* instance = FindInstance(handle);
    if (instance == nullptr || instance->owner != &owner)
        return Fail(error, "Lua script instance handle does not belong to this Entity.");
    return CallCallback(*instance, "OnCreate", 0.0F, nullptr, error);
}

bool LuaScriptRuntime::InvokeOnUpdate(
    ScriptInstanceHandle handle, const ScriptExecutionContext& context, std::string* error)
{
    Instance* instance = FindInstance(handle);
    if (instance == nullptr || instance->owner != &context.entity)
        return Fail(error, "Lua script instance handle does not belong to this Entity.");
    return CallCallback(*instance, "OnUpdate", context.deltaSeconds, &context.input, error);
}

bool LuaScriptRuntime::InvokeOnUIButtonClicked(
    ScriptInstanceHandle handle, std::string* error)
{
    Instance* instance = FindInstance(handle);
    if (instance == nullptr || instance->owner == nullptr)
        return Fail(error, "Lua script instance handle is no longer available.");
    return CallCallback(*instance, "OnUIButtonClicked", 0.0F, nullptr, error);
}

void LuaScriptRuntime::InvokeOnDestroy(ScriptInstanceHandle handle, Entity& owner) noexcept
{
    Instance* instance = FindInstance(handle);
    if (instance == nullptr || instance->owner != &owner) return;
    try
    {
        (void)CallCallback(*instance, "OnDestroy", 0.0F, nullptr, nullptr);
    }
    catch (...)
    {
        // Destruction is best-effort and must not escape Scene::Stop.
    }
}
} // namespace ember
