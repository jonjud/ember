cmake_minimum_required(VERSION 3.24)

cmake_policy(SET CMP0091 NEW)

project(EMBER
    VERSION 0.1.0
    DESCRIPTION "A lightweight, 2D-first game engine"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EMBER_BUILD_EDITOR "Build the graphical Editor" ON)
option(EMBER_BUILD_RUNTIME "Build the standalone game runtime" ON)
option(EMBER_SKIP_AUDIO_DEVICE_TESTS "Skip tests that require an audio device" OFF)
option(EMBER_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(EMBER_WARNINGS_AS_ERRORS "Treat project compiler warnings as errors" OFF)

if(EMBER_ENABLE_SANITIZERS AND NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    message(FATAL_ERROR "EMBER_ENABLE_SANITIZERS requires Clang or GCC")
endif()

# Use the static MSVC runtime for standalone Windows exports.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(CTest)
find_package(Python3 COMPONENTS Interpreter QUIET)
include(FetchContent)
find_package(Threads REQUIRED)

set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG 9cca280a4d0ccf0c08f47a99aa71d1b0e52f8d03 # v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

# Box2D is the physics backend. Keep its own samples and tests disabled;
# EMBER owns the integration and its test coverage.
set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(BOX2D_DOCS OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_PROFILE OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    box2d
    GIT_REPOSITORY https://github.com/erincatto/box2d.git
    GIT_TAG 178495ba35695aefe9c321e569d2277f06db3b90 # v3.2.0
)
FetchContent_MakeAvailable(box2d)

set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG 877399b2b2cf21e67554ed9046410f268ce1d1b2 # release-3.2.10
)

FetchContent_MakeAvailable(SDL3)

# Keep SDL_image focused on the common 2D project formats.
set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_INSTALL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_VENDORED OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_BACKEND_STB ON CACHE BOOL "" FORCE)
set(SDLIMAGE_BMP ON CACHE BOOL "" FORCE)
set(SDLIMAGE_JPG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_PNG ON CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_GIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_LBM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PCX OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PNM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_QOI OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_SVG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TGA OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XCF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XPM OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_XV OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3_image
    GIT_REPOSITORY https://github.com/libsdl-org/SDL_image.git
    GIT_TAG 11154afb7855293159588b245b446a4ef09e574f # release-3.2.4
)

FetchContent_MakeAvailable(SDL3_image)

# Dear ImGui is an editor-only dependency. It is deliberately excluded from
# ember_engine so runtime/game builds do not inherit editor UI code.
if(EMBER_BUILD_EDITOR)
    FetchContent_Declare(
        imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG 4806a1924ff6181180bf5e4b8b79ab4394118875 # v1.91.9b-docking
    )
    FetchContent_MakeAvailable(imgui)
endif()


# Lua 5.5.1 is compiled as a private static dependency. Only approved standard
# libraries are compiled into the backend; filesystem/process libraries are omitted.
FetchContent_Declare(
    lua
    GIT_REPOSITORY https://github.com/lua/lua.git
    GIT_TAG 7579fc9d7ed90240487251dfb69168f8e64e9294 # v5.5.1
)
FetchContent_GetProperties(lua)
if(NOT lua_POPULATED)
    FetchContent_Populate(lua)
endif()

add_library(ember_lua STATIC
    ${lua_SOURCE_DIR}/lapi.c
    ${lua_SOURCE_DIR}/lcode.c
    ${lua_SOURCE_DIR}/lctype.c
    ${lua_SOURCE_DIR}/ldebug.c
    ${lua_SOURCE_DIR}/ldo.c
    ${lua_SOURCE_DIR}/ldump.c
    ${lua_SOURCE_DIR}/lfunc.c
    ${lua_SOURCE_DIR}/lgc.c
    ${lua_SOURCE_DIR}/llex.c
    ${lua_SOURCE_DIR}/lmem.c
    ${lua_SOURCE_DIR}/lobject.c
    ${lua_SOURCE_DIR}/lopcodes.c
    ${lua_SOURCE_DIR}/lparser.c
    ${lua_SOURCE_DIR}/lstate.c
    ${lua_SOURCE_DIR}/lstring.c
    ${lua_SOURCE_DIR}/ltable.c
    ${lua_SOURCE_DIR}/ltm.c
    ${lua_SOURCE_DIR}/lundump.c
    ${lua_SOURCE_DIR}/lvm.c
    ${lua_SOURCE_DIR}/lzio.c
    ${lua_SOURCE_DIR}/lauxlib.c
    ${lua_SOURCE_DIR}/lbaselib.c
    ${lua_SOURCE_DIR}/lmathlib.c
    ${lua_SOURCE_DIR}/lstrlib.c
    ${lua_SOURCE_DIR}/ltablib.c
    ${lua_SOURCE_DIR}/lutf8lib.c
)
target_include_directories(ember_lua PUBLIC ${lua_SOURCE_DIR})
set_target_properties(ember_lua PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON)

# miniaudio is compiled once behind EMBER's engine-owned audio facade.
FetchContent_Declare(
    miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG 877ea4a7c2601c7b0f2a44e83dfac42e6470fea6 # 0.11.26
)
FetchContent_GetProperties(miniaudio)
if(NOT miniaudio_POPULATED)
    FetchContent_Populate(miniaudio)
endif()

add_library(ember_miniaudio STATIC ${miniaudio_SOURCE_DIR}/miniaudio.c)
target_include_directories(ember_miniaudio PUBLIC ${miniaudio_SOURCE_DIR})

add_library(ember_engine_core STATIC
    src/Engine/Core/Logger.cpp
    src/Engine/Core/FileSystem.cpp
    src/Engine/Scripting/LuaScriptRuntime.cpp
    src/Engine/Core/Application.cpp
    src/Engine/Core/Time.cpp
    src/Engine/Audio/AudioEngine.cpp
    src/Engine/Resources/AssetDirectory.cpp
    src/Engine/Resources/AssetManager.cpp
    src/Engine/Resources/AssetImportService.cpp
    src/Engine/Resources/AssetRegistry.cpp
    src/Engine/Resources/AssetMetadataStore.cpp
    src/Engine/Project/ProjectConfigurationStore.cpp
    src/Engine/Project/ProjectExporter.cpp
    src/Engine/Project/ProjectTemplateService.cpp
    src/Engine/Resources/TextureCache.cpp
    src/Engine/Scene/Scene.cpp
    src/Engine/Physics/PhysicsWorld.cpp
    src/Engine/Scene/SceneSerializer.cpp
    src/Engine/Renderer/Camera2D.cpp
    src/Engine/Platform/Input.cpp
    src/Engine/Platform/InputMap.cpp
    src/Engine/Renderer/Renderer2D.cpp
)

target_include_directories(ember_engine_core PUBLIC src)
target_link_libraries(ember_engine_core PUBLIC SDL3::SDL3 SDL3_image::SDL3_image nlohmann_json::nlohmann_json Threads::Threads PRIVATE box2d::box2d ember_miniaudio ember_lua)


# Public engine umbrella. The implementation is compiled exactly once in the
# static core so unit tests do not rebuild Scene.cpp / PhysicsWorld.cpp per target.
add_library(ember_engine INTERFACE)
target_include_directories(ember_engine INTERFACE src)
target_link_libraries(ember_engine INTERFACE ember_engine_core)

if(EMBER_BUILD_EDITOR)
add_library(ember_imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdl3.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_sdlrenderer3.cpp
)
target_include_directories(ember_imgui PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(ember_imgui PUBLIC SDL3::SDL3)

add_executable(ember_editor WIN32
    src/main.cpp
    src/Editor/EditorApplication.cpp
    src/Editor/EditorApplicationProject.cpp
    src/Editor/EditorApplicationAssets.cpp
    src/Editor/EditorApplicationPanels.cpp
    src/Editor/EditorSceneHistoryController.cpp
    src/Editor/EditorSceneFileService.cpp
    src/Editor/EditorEntityOperationsController.cpp
    src/Editor/EditorInputBindingController.cpp
    src/Editor/EditorKeyboardShortcutProcessor.cpp
    src/Editor/EditorPlayModeMovementController.cpp
    src/Editor/EditorScriptSourceFileService.cpp
    src/Editor/EditorScriptSourceWorkflow.cpp
    src/Editor/EditorAssetPreviewService.cpp
    src/Editor/EditorAssetPreviewController.cpp
    src/Editor/EditorScriptValidationService.cpp
    src/Editor/EditorStartupSceneService.cpp
    src/Editor/EditorStartupSceneWorkflow.cpp
    src/Editor/EditorProjectSettingsAdapter.cpp
    src/Editor/EditorProjectSettingsWorkflow.cpp
    src/Editor/EditorComponentSetup.cpp
    src/Editor/EditorPlatformLifecycle.cpp
    src/Editor/EditorFontConfiguration.cpp
    src/Editor/EditorEventProcessor.cpp
    src/Editor/EditorDialogResultProcessor.cpp
    src/Editor/EditorDialogResultWorkflow.cpp
    src/Editor/EditorDialogFileActions.cpp
    src/Editor/EditorStartupConfiguration.cpp
    src/Editor/EditorContentDiscovery.cpp
    src/Editor/EditorStatusBar.cpp
    src/Editor/EditorConsolePanel.cpp
    src/Editor/EditorExportWindowsPanel.cpp
    src/Editor/EditorNewProjectPanel.cpp
    src/Editor/EditorDocumentationPanel.cpp
    src/Editor/EditorScriptSourcePanel.cpp
    src/Editor/EditorSceneHierarchyPanel.cpp
    src/Editor/EditorInputSettingsPanel.cpp
    src/Editor/EditorProjectSettingsPanel.cpp
    src/Editor/EditorAssetBrowserPanel.cpp
    src/Editor/EditorDockSpacePanel.cpp
    src/Editor/EditorStudioBrandingPanel.cpp
    src/Editor/EditorUnsavedSceneDialogPanel.cpp
    src/Editor/EditorUnsavedScriptExitDialogPanel.cpp
    src/Editor/EditorViewportPanel.cpp
    src/Editor/EditorViewportUIOverlay.cpp
    src/Editor/EditorMenuBarPanel.cpp
    src/Editor/EditorInspectorPanel.cpp
    src/Editor/EditorInspectorMultiSelection.cpp
    src/Editor/EditorCodeRelationshipGraphPanel.cpp
    src/Editor/KnowledgeHub.cpp
    src/Editor/CompilationDatabase.cpp
    src/Editor/LspMessageCodec.cpp
    src/Editor/LspProcess.cpp
    src/Editor/ClangdDiscovery.cpp
    src/Editor/ClangdSession.cpp
    src/Editor/CodeGraphDataModel.cpp
    src/Editor/QuietIntelligenceModel.cpp
    src/Editor/EditorQuietIntelligencePanel.cpp
    src/Editor/BoundedIncludeTraversalController.cpp
    src/Editor/MarkdownRenderer.cpp
    src/Editor/EditorThemePreferences.cpp
    src/Editor/EditorThemeFile.cpp
    src/Editor/EditorStudioBranding.cpp
)
target_include_directories(ember_editor PRIVATE src)
target_compile_definitions(ember_editor PRIVATE EMBER_ENGINE_VERSION="${PROJECT_VERSION}")
target_link_libraries(ember_editor PRIVATE ember_engine ember_imgui SDL3::SDL3 SDL3_image::SDL3_image)
if(MSVC)
    target_link_options(ember_editor PRIVATE "/ENTRY:wmainCRTStartup")
endif()

# Package only pages registered in the Documentation Center catalog.
# Internal handoff notes and authoring templates remain in the source tree.
add_custom_command(TARGET ember_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND}
        "-DDOCS_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/docs"
        "-DDOCS_DEST=$<TARGET_FILE_DIR:ember_editor>/documentation"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tools/PackageDocumentation.cmake"
    VERBATIM
)

# Bundle the SIL Open Font License Noto Sans Thai font with the Editor.
add_custom_command(TARGET ember_editor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:ember_editor>/fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/NotoSansThai-VF.ttf"
        "$<TARGET_FILE_DIR:ember_editor>/fonts/NotoSansThai-VF.ttf"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/OFL-NotoSansThai.txt"
        "$<TARGET_FILE_DIR:ember_editor>/fonts/OFL-NotoSansThai.txt"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
        "$<TARGET_FILE_DIR:ember_editor>/LICENSE"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        "$<TARGET_FILE_DIR:ember_editor>/THIRD_PARTY_NOTICES.md"
    VERBATIM
)

endif()


if(EMBER_BUILD_RUNTIME)
# Standalone game runtime: intentionally excludes Dear ImGui and all Editor code.
add_executable(ember_runtime
    src/Runtime/main.cpp
    src/Runtime/RuntimeApplication.cpp
)
target_include_directories(ember_runtime PRIVATE src)
target_link_libraries(ember_runtime PRIVATE ember_engine SDL3::SDL3)

# Stage shared runtime dependencies and legal notices beside the executable.
# The exporter copies the notices into every standalone game package.
add_custom_command(TARGET ember_runtime POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3::SDL3>
        $<TARGET_FILE_DIR:ember_runtime>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL3_image::SDL3_image>
        $<TARGET_FILE_DIR:ember_runtime>
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
        "$<TARGET_FILE_DIR:ember_runtime>/THIRD_PARTY_NOTICES.md"
    VERBATIM
)

endif()


# Centralized test target setup. Engine implementation sources are filtered
# from individual test targets and resolved from ember_engine_core instead.
function(ember_add_test)
    cmake_parse_arguments(EMBER_TEST "NO_CTEST" "NAME;TIMEOUT" "SOURCES;LIBS" ${ARGN})
    if(NOT EMBER_TEST_NAME)
        message(FATAL_ERROR "ember_add_test requires NAME")
    endif()

    set(_test_sources ${EMBER_TEST_SOURCES})
    list(FILTER _test_sources EXCLUDE REGEX "^src/Engine/")
    add_executable(${EMBER_TEST_NAME} ${_test_sources})
    target_include_directories(${EMBER_TEST_NAME} PRIVATE src)
    target_link_libraries(${EMBER_TEST_NAME} PRIVATE ember_engine_core ${EMBER_TEST_LIBS})
    target_precompile_headers(${EMBER_TEST_NAME} PRIVATE tests/TestSupport.hpp)

    if(MSVC)
        target_compile_options(${EMBER_TEST_NAME} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${EMBER_TEST_NAME} PRIVATE -Wall -Wextra -Wpedantic)
        if(EMBER_WARNINGS_AS_ERRORS)
            target_compile_options(${EMBER_TEST_NAME} PRIVATE -Werror)
        endif()
        if(EMBER_ENABLE_SANITIZERS)
            target_compile_options(${EMBER_TEST_NAME} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${EMBER_TEST_NAME} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()

    if(WIN32)
        add_custom_command(TARGET ${EMBER_TEST_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3::SDL3> $<TARGET_FILE_DIR:${EMBER_TEST_NAME}>
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_FILE:SDL3_image::SDL3_image> $<TARGET_FILE_DIR:${EMBER_TEST_NAME}>
            VERBATIM
        )
    endif()

    if(NOT EMBER_TEST_NO_CTEST)
        add_test(NAME ${EMBER_TEST_NAME} COMMAND ${EMBER_TEST_NAME})
        if(EMBER_TEST_TIMEOUT)
            set_tests_properties(${EMBER_TEST_NAME} PROPERTIES TIMEOUT ${EMBER_TEST_TIMEOUT})
        else()
            set_tests_properties(${EMBER_TEST_NAME} PROPERTIES TIMEOUT 60)
        endif()
    endif()
endfunction()

function(ember_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
        if(EMBER_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
        if(EMBER_ENABLE_SANITIZERS)
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        endif()
    endif()
endfunction()

ember_apply_warnings(ember_engine_core)

if(BUILD_TESTING)
    ember_add_test(
        NAME ember_file_system_tests
        SOURCES tests/FileSystemTests.cpp
    )
    ember_add_test(
        NAME ember_editor_script_validation_service_tests
        SOURCES tests/EditorScriptValidationServiceTests.cpp
        src/Editor/EditorScriptValidationService.cpp
    )
    target_include_directories(ember_editor_script_validation_service_tests PRIVATE src)
    target_link_libraries(ember_editor_script_validation_service_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_script_source_workflow_tests
        SOURCES tests/EditorScriptSourceWorkflowTests.cpp
        src/Editor/EditorScriptSourceWorkflow.cpp
        src/Editor/EditorScriptSourceFileService.cpp
        src/Editor/EditorScriptValidationService.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_script_source_workflow_tests PRIVATE src)
    target_link_libraries(ember_editor_script_source_workflow_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_script_source_file_service_tests
        SOURCES tests/EditorScriptSourceFileServiceTests.cpp
        src/Editor/EditorScriptSourceFileService.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_script_source_file_service_tests PRIVATE src)

    ember_add_test(
        NAME ember_editor_asset_preview_service_tests
        SOURCES tests/EditorAssetPreviewServiceTests.cpp
        src/Editor/EditorAssetPreviewService.cpp
    )
    target_include_directories(ember_editor_asset_preview_service_tests PRIVATE src)
    target_link_libraries(ember_editor_asset_preview_service_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_startup_scene_service_tests
        SOURCES tests/EditorStartupSceneServiceTests.cpp
        src/Editor/EditorStartupSceneService.cpp
    )
    target_include_directories(ember_editor_startup_scene_service_tests PRIVATE src)
    target_link_libraries(ember_editor_startup_scene_service_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_startup_scene_workflow_tests
        SOURCES
            tests/EditorStartupSceneWorkflowTests.cpp
            src/Editor/EditorStartupSceneWorkflow.cpp
            src/Editor/EditorStartupSceneService.cpp
    )
    target_include_directories(ember_editor_startup_scene_workflow_tests PRIVATE src)
    target_link_libraries(ember_editor_startup_scene_workflow_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_theme_tests
        SOURCES tests/EditorThemeTests.cpp
    )
    target_include_directories(ember_editor_theme_tests PRIVATE src)
ember_add_test(
        NAME ember_editor_theme_preferences_tests
        SOURCES tests/EditorThemePreferencesTests.cpp
        src/Editor/EditorThemePreferences.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_theme_preferences_tests PRIVATE src)
    target_link_libraries(ember_editor_theme_preferences_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_editor_studio_branding_tests
        SOURCES tests/EditorStudioBrandingTests.cpp
        src/Editor/EditorStudioBranding.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_studio_branding_tests PRIVATE src)
    target_link_libraries(ember_editor_studio_branding_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_editor_theme_file_tests
        SOURCES tests/EditorThemeFileTests.cpp
        src/Editor/EditorThemeFile.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_theme_file_tests PRIVATE src)
    target_link_libraries(ember_editor_theme_file_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_logging_tests
        SOURCES tests/LoggingTests.cpp
        src/Engine/Core/Logger.cpp
        NO_CTEST
    )
    target_include_directories(ember_logging_tests PRIVATE src)
    target_link_libraries(ember_logging_tests PRIVATE Threads::Threads)
    add_test(NAME ember_logging_history_tests COMMAND ember_logging_tests history)
    add_test(NAME ember_logging_recording_sink_tests COMMAND ember_logging_tests recording)
    add_test(NAME ember_logging_file_sink_tests COMMAND ember_logging_tests file)
    add_test(NAME ember_logging_file_rotation_tests COMMAND ember_logging_tests rotation)
    add_test(NAME ember_logging_zero_capacity_sink_tests COMMAND ember_logging_tests zero-capacity)
    set_tests_properties(ember_logging_recording_sink_tests ember_logging_file_sink_tests ember_logging_file_rotation_tests ember_logging_zero_capacity_sink_tests PROPERTIES TIMEOUT 30)
    add_test(NAME ember_logging_concurrency_tests COMMAND ember_logging_tests concurrency)
    set_tests_properties(ember_logging_history_tests ember_logging_concurrency_tests PROPERTIES TIMEOUT 60)

    if(NOT EMBER_SKIP_AUDIO_DEVICE_TESTS)
ember_add_test(
        NAME ember_audio_engine_tests
        SOURCES tests/AudioEngineTests.cpp
        src/Engine/Audio/AudioEngine.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_audio_engine_tests PRIVATE src ${miniaudio_SOURCE_DIR})
    target_link_libraries(ember_audio_engine_tests PRIVATE ember_miniaudio)
ember_add_test(
        NAME ember_audio_scene_tests
        SOURCES tests/AudioSceneTests.cpp
        src/Engine/Audio/AudioEngine.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Core/FileSystem.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_audio_scene_tests PRIVATE src ${miniaudio_SOURCE_DIR})
    target_link_libraries(ember_audio_scene_tests PRIVATE
        box2d::box2d ember_miniaudio nlohmann_json::nlohmann_json)

endif()

ember_add_test(
        NAME ember_ui_components_tests
        SOURCES tests/UIComponentsTests.cpp
    )
    target_include_directories(ember_ui_components_tests PRIVATE src)
    target_link_libraries(ember_ui_components_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_ui_input_tests
        SOURCES tests/UIInputRouterTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_ui_input_tests PRIVATE src)
    target_link_libraries(ember_ui_input_tests PRIVATE nlohmann_json::nlohmann_json box2d::box2d)
ember_add_test(
        NAME ember_physics_components_tests
        SOURCES tests/PhysicsComponentsTests.cpp
    )
    target_include_directories(ember_physics_components_tests PRIVATE src)
    target_link_libraries(ember_physics_components_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_physics_world_tests
        SOURCES tests/PhysicsWorldTests.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_physics_world_tests PRIVATE src)
    target_link_libraries(ember_physics_world_tests PRIVATE box2d::box2d)
ember_add_test(
        NAME ember_scene_physics_tests
        SOURCES tests/ScenePhysicsTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_scene_physics_tests PRIVATE src)
    target_link_libraries(ember_scene_physics_tests PRIVATE box2d::box2d)
ember_add_test(
        NAME ember_sprite_animation_tests
        SOURCES tests/SpriteAnimationTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_sprite_animation_tests PRIVATE src)
    target_link_libraries(ember_sprite_animation_tests PRIVATE box2d::box2d)
ember_add_test(
        NAME ember_input_map_tests
        SOURCES tests/InputMapTests.cpp
        src/Engine/Platform/InputMap.cpp
    )
    target_include_directories(ember_input_map_tests PRIVATE src)
    # InputMap exposes SDL_Scancode in its public API. Linking SDL3 supplies
    # the SDL include path and definitions without initializing SDL at runtime.
    target_link_libraries(ember_input_map_tests PRIVATE SDL3::SDL3)
ember_add_test(
        NAME ember_scene_tests
        SOURCES tests/SceneTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
    )
    target_include_directories(ember_scene_tests PRIVATE src)
    target_link_libraries(ember_scene_tests PRIVATE box2d::box2d)
ember_add_test(
        NAME ember_component_tests
        SOURCES tests/ComponentTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
        src/Engine/Platform/Input.cpp
        src/Engine/Platform/InputMap.cpp
    )
    target_include_directories(ember_component_tests PRIVATE src)
    target_link_libraries(ember_component_tests PRIVATE box2d::box2d SDL3::SDL3)
    # SDL3 is a shared dependency of Input.cpp; place the runtime DLL beside
    # the test executable so Windows can load it before entering main().
    
set_tests_properties(ember_component_tests PROPERTIES TIMEOUT 60)

    ember_add_test(
        NAME ember_script_component_tests
        SOURCES tests/ScriptComponentTests.cpp
    )
    target_include_directories(ember_script_component_tests PRIVATE src)
    target_link_libraries(ember_script_component_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_script_runtime_scene_tests
        SOURCES tests/ScriptRuntimeSceneTests.cpp
    )
    target_include_directories(ember_script_runtime_scene_tests PRIVATE src)
    target_link_libraries(ember_script_runtime_scene_tests PRIVATE ember_engine)
    
ember_add_test(
        NAME ember_component_registry_tests
        SOURCES tests/ComponentRegistryTests.cpp
    )
    target_include_directories(ember_component_registry_tests PRIVATE src)
    target_link_libraries(ember_component_registry_tests PRIVATE ember_engine)
ember_add_test(
        NAME ember_texture_cache_tests
        SOURCES tests/TextureCacheTests.cpp
        src/Engine/Resources/TextureCache.cpp
    )
    target_include_directories(ember_texture_cache_tests PRIVATE src)
ember_add_test(
        NAME ember_asset_directory_tests
        SOURCES tests/AssetDirectoryTests.cpp
        src/Engine/Resources/AssetDirectory.cpp
    )
    target_include_directories(ember_asset_directory_tests PRIVATE src)
ember_add_test(
        NAME ember_scene_serializer_tests
        SOURCES tests/SceneSerializerTests.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
        src/Engine/Scene/SceneSerializer.cpp
    )
    target_include_directories(ember_scene_serializer_tests PRIVATE src)
    target_link_libraries(ember_scene_serializer_tests PRIVATE nlohmann_json::nlohmann_json box2d::box2d)
ember_add_test(
        NAME ember_editor_scene_file_service_tests
        SOURCES
            tests/EditorSceneFileServiceTests.cpp
            src/Editor/EditorSceneFileService.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
        src/Engine/Scene/SceneSerializer.cpp
        src/Engine/Project/ProjectConfigurationStore.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_editor_scene_file_service_tests PRIVATE src)
    target_link_libraries(ember_editor_scene_file_service_tests PRIVATE nlohmann_json::nlohmann_json box2d::box2d)
ember_add_test(
        NAME ember_editor_scene_history_controller_tests
        SOURCES tests/EditorSceneHistoryControllerTests.cpp
        src/Editor/EditorSceneHistoryController.cpp
        src/Engine/Scene/Scene.cpp
        src/Engine/Physics/PhysicsWorld.cpp
        src/Engine/Scene/SceneSerializer.cpp
    )
    target_include_directories(ember_editor_scene_history_controller_tests PRIVATE src)
    target_link_libraries(ember_editor_scene_history_controller_tests PRIVATE nlohmann_json::nlohmann_json box2d::box2d)
ember_add_test(
        NAME ember_scene_undo_history_tests
        SOURCES tests/SceneUndoHistoryTests.cpp
    )
    target_include_directories(ember_scene_undo_history_tests PRIVATE src)
ember_add_test(
        NAME ember_editor_entity_operations_controller_tests
        SOURCES
            tests/EditorEntityOperationsControllerTests.cpp
            src/Editor/EditorEntityOperationsController.cpp
    )
    target_include_directories(ember_editor_entity_operations_controller_tests PRIVATE src)
    target_link_libraries(ember_editor_entity_operations_controller_tests PRIVATE ember_engine_core)
ember_add_test(
        NAME ember_entity_selection_tests
        SOURCES tests/EntitySelectionTests.cpp
    )
    target_include_directories(ember_entity_selection_tests PRIVATE src)
ember_add_test(
        NAME ember_asset_metadata_tests
        SOURCES tests/AssetMetadataTests.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_asset_metadata_tests PRIVATE src)
    target_link_libraries(ember_asset_metadata_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_asset_registry_tests
        SOURCES tests/AssetRegistryTests.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_asset_registry_tests PRIVATE src)
    target_link_libraries(ember_asset_registry_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_asset_manager_tests
        SOURCES tests/AssetManagerTests.cpp
        src/Engine/Resources/AssetManager.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Resources/TextureCache.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_asset_manager_tests PRIVATE src)
    target_link_libraries(ember_asset_manager_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_project_exporter_tests
        SOURCES tests/ProjectExporterTests.cpp
        src/Engine/Project/ProjectExporter.cpp
        src/Engine/Project/ProjectConfigurationStore.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_project_exporter_tests PRIVATE src)
    target_link_libraries(ember_project_exporter_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_project_template_tests
        SOURCES tests/ProjectTemplateTests.cpp
    )
    target_include_directories(ember_project_template_tests PRIVATE src)
    target_link_libraries(ember_project_template_tests PRIVATE ember_engine)
    
ember_add_test(
        NAME ember_editor_project_settings_adapter_tests
        SOURCES tests/EditorProjectSettingsAdapterTests.cpp
        src/Editor/EditorProjectSettingsAdapter.cpp
    )
    target_include_directories(ember_editor_project_settings_adapter_tests PRIVATE src)
    target_link_libraries(ember_editor_project_settings_adapter_tests PRIVATE ember_engine)
ember_add_test(
        NAME ember_editor_project_settings_workflow_tests
        SOURCES tests/EditorProjectSettingsWorkflowTests.cpp
        src/Editor/EditorProjectSettingsWorkflow.cpp
        src/Editor/EditorProjectSettingsAdapter.cpp
    )
    target_include_directories(ember_editor_project_settings_workflow_tests PRIVATE src)
    target_link_libraries(ember_editor_project_settings_workflow_tests PRIVATE ember_engine)
ember_add_test(
        NAME ember_editor_input_binding_controller_tests
        SOURCES tests/EditorInputBindingControllerTests.cpp
        src/Editor/EditorInputBindingController.cpp
    )
    target_include_directories(ember_editor_input_binding_controller_tests PRIVATE src)
    target_link_libraries(ember_editor_input_binding_controller_tests PRIVATE ember_engine)

    ember_add_test(
        NAME ember_editor_keyboard_shortcut_processor_tests
        SOURCES tests/EditorKeyboardShortcutProcessorTests.cpp
        src/Editor/EditorKeyboardShortcutProcessor.cpp
    )
    target_include_directories(ember_editor_keyboard_shortcut_processor_tests PRIVATE src)
    target_link_libraries(ember_editor_keyboard_shortcut_processor_tests PRIVATE ember_engine SDL3::SDL3)

ember_add_test(
        NAME ember_editor_play_mode_movement_controller_tests
        SOURCES tests/EditorPlayModeMovementControllerTests.cpp
        src/Editor/EditorPlayModeMovementController.cpp
    )
    target_include_directories(ember_editor_play_mode_movement_controller_tests PRIVATE src)
    target_link_libraries(ember_editor_play_mode_movement_controller_tests PRIVATE ember_engine)
ember_add_test(
        NAME ember_editor_dialog_file_actions_tests
        SOURCES tests/EditorDialogFileActionsTests.cpp
        src/Editor/EditorDialogFileActions.cpp
        src/Editor/EditorThemeFile.cpp
        src/Editor/EditorThemePreferences.cpp
        src/Editor/EditorStudioBranding.cpp
    )
    target_include_directories(ember_editor_dialog_file_actions_tests PRIVATE src)
    target_link_libraries(ember_editor_dialog_file_actions_tests PRIVATE ember_engine)

ember_add_test(
        NAME ember_project_configuration_tests
        SOURCES tests/ProjectConfigurationTests.cpp
        src/Engine/Project/ProjectConfigurationStore.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_project_configuration_tests PRIVATE src)
    target_link_libraries(ember_project_configuration_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_lua_script_runtime_tests
        SOURCES tests/LuaScriptRuntimeTests.cpp
    )
    target_include_directories(ember_lua_script_runtime_tests PRIVATE src)
    target_link_libraries(ember_lua_script_runtime_tests PRIVATE ember_engine SDL3::SDL3)
    
ember_add_test(
        NAME ember_asset_import_service_tests
        SOURCES tests/AssetImportServiceTests.cpp
        src/Engine/Resources/AssetImportService.cpp
        src/Engine/Resources/AssetRegistry.cpp
        src/Engine/Resources/AssetMetadataStore.cpp
        src/Engine/Resources/AssetDirectory.cpp
        src/Engine/Core/FileSystem.cpp
    )
    target_include_directories(ember_asset_import_service_tests PRIVATE src)
    target_link_libraries(ember_asset_import_service_tests PRIVATE nlohmann_json::nlohmann_json)
endif()

if(EMBER_BUILD_EDITOR)
    ember_apply_warnings(ember_imgui)
    ember_apply_warnings(ember_editor)
endif()
if(EMBER_BUILD_RUNTIME)
    ember_apply_warnings(ember_runtime)
endif()

if(EMBER_BUILD_EDITOR AND BUILD_TESTING)
if(BUILD_TESTING)
    ember_add_test(
        NAME ember_markdown_renderer_tests
        SOURCES tests/MarkdownRendererTests.cpp
        src/Editor/MarkdownRenderer.cpp
    )
    target_include_directories(ember_markdown_renderer_tests PRIVATE src)
    target_link_libraries(ember_markdown_renderer_tests PRIVATE ember_imgui SDL3::SDL3 SDL3_image::SDL3_image)
endif()


endif()

if(BUILD_TESTING)
    ember_add_test(
        NAME ember_knowledge_hub_tests
        SOURCES tests/KnowledgeHubTests.cpp
        src/Editor/KnowledgeHub.cpp
    )
    target_include_directories(ember_knowledge_hub_tests PRIVATE src)
    target_link_libraries(ember_knowledge_hub_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_compilation_database_tests
        SOURCES tests/CompilationDatabaseTests.cpp
        src/Editor/CompilationDatabase.cpp
    )
    target_include_directories(ember_compilation_database_tests PRIVATE src)
    target_link_libraries(ember_compilation_database_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_lsp_message_codec_tests
        SOURCES tests/LspMessageCodecTests.cpp
        src/Editor/LspMessageCodec.cpp
    )
    target_include_directories(ember_lsp_message_codec_tests PRIVATE src)
    target_link_libraries(ember_lsp_message_codec_tests PRIVATE nlohmann_json::nlohmann_json)
ember_add_test(
        NAME ember_clangd_discovery_tests
        SOURCES tests/ClangdDiscoveryTests.cpp
        src/Editor/ClangdDiscovery.cpp
    )
    target_include_directories(ember_clangd_discovery_tests PRIVATE src)
ember_add_test(
        NAME ember_lsp_process_tests
        SOURCES tests/LspProcessTests.cpp
        src/Editor/LspMessageCodec.cpp
        src/Editor/LspProcess.cpp
        src/Editor/ClangdSession.cpp
        src/Editor/CompilationDatabase.cpp
    )
    target_include_directories(ember_lsp_process_tests PRIVATE src)
    target_link_libraries(ember_lsp_process_tests PRIVATE nlohmann_json::nlohmann_json)
# The process test exercises the dedicated 15-second document-link timeout plus
# several independent LSP lifecycle scenarios; leave room for slower CI runners.
set_tests_properties(ember_lsp_process_tests PROPERTIES TIMEOUT 60)

    # Exercise the real external clangd when available; absence is an explicit
    # CTest skip and never becomes an Engine build/runtime dependency.
    ember_add_test(
        NAME ember_clangd_integration_tests
        SOURCES tests/ClangdIntegrationTests.cpp
        src/Editor/LspMessageCodec.cpp
        src/Editor/LspProcess.cpp
        src/Editor/ClangdSession.cpp
        src/Editor/ClangdDiscovery.cpp
        src/Editor/CompilationDatabase.cpp
        src/Editor/BoundedIncludeTraversalController.cpp
    )
    target_include_directories(ember_clangd_integration_tests PRIVATE src)
    target_link_libraries(ember_clangd_integration_tests PRIVATE nlohmann_json::nlohmann_json)
set_tests_properties(ember_clangd_integration_tests PROPERTIES
        TIMEOUT 75
        SKIP_RETURN_CODE 77
    )

    ember_add_test(
        NAME ember_code_graph_data_model_tests
        SOURCES tests/CodeGraphDataModelTests.cpp
        src/Editor/CodeGraphDataModel.cpp
    )
    target_include_directories(ember_code_graph_data_model_tests PRIVATE src)
    target_link_libraries(ember_code_graph_data_model_tests PRIVATE nlohmann_json::nlohmann_json)

    ember_add_test(
        NAME ember_quiet_intelligence_model_tests
        SOURCES tests/QuietIntelligenceModelTests.cpp
        src/Editor/QuietIntelligenceModel.cpp
        src/Editor/CodeGraphDataModel.cpp
    )
    target_include_directories(ember_quiet_intelligence_model_tests PRIVATE src)
    target_link_libraries(ember_quiet_intelligence_model_tests PRIVATE nlohmann_json::nlohmann_json)

    ember_add_test(
        NAME ember_bounded_include_traversal_tests
        SOURCES tests/BoundedIncludeTraversalTests.cpp
        src/Editor/BoundedIncludeTraversalController.cpp
    )
    target_include_directories(ember_bounded_include_traversal_tests PRIVATE src)
    target_link_libraries(ember_bounded_include_traversal_tests PRIVATE nlohmann_json::nlohmann_json)
endif()


if(BUILD_TESTING AND EMBER_BUILD_RUNTIME)
    ember_add_test(
        NAME ember_topdown_arena_export_tests
        SOURCES tests/TopdownArenaExportTests.cpp
    )
    target_compile_definitions(ember_topdown_arena_export_tests PRIVATE
        EMBER_TOPDOWN_ARENA_PROJECT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/examples/topdown-arena"
    )
endif()

if(BUILD_TESTING AND Python3_Interpreter_FOUND)
    add_test(
        NAME ember_topdown_arena_sample_tests
        COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/TopdownArenaSampleTests.py"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(
        NAME ember_documentation_catalog_tests
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_documentation.py"
    )
    add_test(
        NAME ember_documentation_bundle_tests
        COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/DocumentationBundleTests.py"
            "${CMAKE_COMMAND}"
            "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(
        NAME ember_third_party_notices_tests
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_third_party_notices.py"
    )
endif()

if(EMBER_BUILD_EDITOR)
    set_target_properties(ember_editor PROPERTIES
    OUTPUT_NAME "ember"
)
endif()

# Install a self-contained Editor layout. Documentation remains available
# offline and can be replaced independently with a newer compatible bundle.
if(EMBER_BUILD_EDITOR)
install(TARGETS ember_editor RUNTIME DESTINATION .)
install(SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/tools/InstallDocumentation.cmake")
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/" DESTINATION fonts
    FILES_MATCHING PATTERN "NotoSansThai-VF.ttf" PATTERN "OFL-NotoSansThai.txt")
install(FILES
    "$<TARGET_FILE:SDL3::SDL3>"
    "$<TARGET_FILE:SDL3_image::SDL3_image>"
    "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
    "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/OFL-NotoSansThai.txt"
    DESTINATION .
)

# Ship the complete learning sample beside the Editor so new users do not
# need to clone the repository to find their first project.
install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples/topdown-arena/"
    DESTINATION "examples/Top-down Arena"
)

endif()
