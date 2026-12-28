# Liberty4Ever on ReXGlue 0.16: the game as a 0.16 title app
# (docs/REXGLUE_UPGRADE.md, "Phase 5 plan").
#
# A project of its own that adds the SDK with add_subdirectory, the way 0.16
# projects consume it. The recompiled code is not generated here: there is no
# default.xex in the repository, so the code the 0.9 codegen produced
# (glue/rexglue-sdk-main/gta4-recomp/generated) is copied into the build
# folder and adapted to 0.16 by tools/rexglue016/adapt_generated.py.
#
# On Android the app is libmain.so, whose SDL_main the activity calls
# (REX_TITLE_APP defines it).

cmake_minimum_required(VERSION 3.25)
project(liberty4ever LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(LIBERTY_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(LIBERTY_SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../rexglue-0.16")

# The port's renderer is the graphics driver of the game.
set(REXGLUE_GTA4_NATIVE ON CACHE BOOL "Build the gta4_native renderer" FORCE)
add_subdirectory("${LIBERTY_SDK_DIR}" rexglue-sdk)

# ---------------------------------------------------------------------------
# The recompiled code, adapted to 0.16.
# ---------------------------------------------------------------------------
set(GTA4_GENERATED_SOURCE "${LIBERTY_REPO_ROOT}/glue/rexglue-sdk-main/gta4-recomp/generated")
set(GTA4_GENERATED "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(GLOB GTA4_GENERATED_INPUTS CONFIGURE_DEPENDS "${GTA4_GENERATED_SOURCE}/*.cpp"
     "${GTA4_GENERATED_SOURCE}/*.h")
if (NOT GTA4_GENERATED_INPUTS)
  message(FATAL_ERROR "The recompiled GTA IV sources were not found in ${GTA4_GENERATED_SOURCE}")
endif ()
# file(COPY) keeps the source time stamps, so the three adapted files are
# copied again at each configure and adapted again; the rest stay as they are.
file(COPY ${GTA4_GENERATED_INPUTS} DESTINATION "${GTA4_GENERATED}")
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
execute_process(
  COMMAND "${Python3_EXECUTABLE}" "${LIBERTY_REPO_ROOT}/tools/rexglue016/adapt_generated.py"
          "${GTA4_GENERATED}"
  RESULT_VARIABLE GTA4_ADAPT_RESULT
)
if (NOT GTA4_ADAPT_RESULT EQUAL 0)
  message(FATAL_ERROR "tools/rexglue016/adapt_generated.py failed (${GTA4_ADAPT_RESULT})")
endif ()
set_property(
  DIRECTORY
  APPEND
  PROPERTY CMAKE_CONFIGURE_DEPENDS "${LIBERTY_REPO_ROOT}/tools/rexglue016/adapt_generated.py"
)

file(GLOB GTA4_RECOMPILED_SOURCES "${GTA4_GENERATED}/gta4_recomp.*.cpp")
rexglue_recomp_options(GTA4_RECOMP_OPTIONS GTA4_RECOMP_OPTIMIZED)
add_library(gta4-recompiled OBJECT ${GTA4_RECOMPILED_SOURCES} "${GTA4_GENERATED}/gta4_init.cpp")
target_include_directories(gta4-recompiled PRIVATE "${GTA4_GENERATED}")
target_link_libraries(gta4-recompiled PRIVATE rex::sdk)
target_compile_options(gta4-recompiled PRIVATE ${GTA4_RECOMP_OPTIONS} -w)
set_target_properties(gta4-recompiled PROPERTIES POSITION_INDEPENDENT_CODE ON)
rexglue_apply_target_settings(gta4-recompiled)

# ---------------------------------------------------------------------------
# The app.
# ---------------------------------------------------------------------------
set(GTA4_APP_SOURCES src/gta4_app016.cpp src/gta4_settings016.cpp src/settings_bridge016.cpp
                      src/renderer_bridge016.cpp)
# The game's hooks, ported from gta4-recomp/src one area at a time
# (tools/rexglue016/port_game_source.py copies them into src/hooks, renamed).
list(
  APPEND
  GTA4_APP_SOURCES
  compat/src/runtime016.cpp
  compat/src/input_trace.cpp
  src/hooks/gta4_app_settings.cpp
  src/hooks/gta4_display_controllers.cpp
  src/hooks/gta4_native_hooks.cpp
  src/hooks/gta4_aspect_hooks.cpp
  src/hooks/gta4_font_selection_trace.cpp
  src/hooks/gta4_presentation_hooks.cpp
  src/hooks/gta4_presentation_options.cpp
  src/hooks/gta4_frontend_hooks.cpp
  src/hooks/gta4_startup.cpp
  src/hooks/gta4_hack_registry.cpp
  src/hooks/pending016.cpp
  # Touch controls (touch_input016.cpp feeds them from 0.16's UI and hid).
  src/touch_input016.cpp
  compat/src/input/absolute_pointer.cpp
  compat/src/input/input_system016.cpp
  compat/src/input/mnk/controller_compatibility.cpp
  compat/src/input/mnk/pointer_motion.cpp
  src/hooks/gta4_touch_coordinator.cpp
  src/hooks/gta4_touch_guest_hooks.cpp
  src/hooks/input/context_touch_activity.cpp
  src/hooks/input/context_touch_activity_context.cpp
  src/hooks/input/context_touch_activity_layout.cpp
  src/hooks/input/context_touch_camera_hooks.cpp
  src/hooks/input/context_touch_context.cpp
  src/hooks/input/context_touch_controls.cpp
  src/hooks/input/context_touch_draw.cpp
  src/hooks/input/context_touch_layout.cpp
  src/hooks/input/context_touch_overlay.cpp
  src/hooks/input/context_touch_settings.cpp
  src/hooks/input/gamepad_touch_overlay.cpp
  src/hooks/input/liberty_touch_overlay.cpp
  # Input, streaming, motion, population, transitions, loading screens, LZX, audio.
  src/hooks/gta4_input_hooks.cpp
  src/hooks/gta4_streaming_hooks.cpp
  src/hooks/gta4_streaming_diagnostics.cpp
  src/hooks/gta4_motion_bridge.cpp
  src/hooks/gta4_motion_hooks.cpp
  src/hooks/gta4_motion_vehicle_hooks.cpp
  src/hooks/gta4_population_hooks.cpp
  src/hooks/gta4_transition_hooks.cpp
  src/hooks/gta4_loading_parallax_fix.cpp
  src/hooks/gta4_lzx_hooks.cpp
  src/hooks/legal_screen_trace.cpp
  src/hooks/gta4_audio_lifetime_trace.cpp
  src/hooks/gta4_audio_ramped_mix.cpp
  "${LIBERTY_SDK_DIR}/src/filesystem/lzx_persistent.cpp"
)
if (ANDROID)
  list(
    APPEND
    GTA4_APP_SOURCES
    src/android/stale_object_guard016.cpp
    # Thermal Guard, performance hint, GPU clock watch; hot-thread pinning;
    # the frame-wait hook. Their threads start when libmain loads, as on 0.9.
    src/hooks/android/android_power.cpp
    src/hooks/android/android_thread_pinning.cpp
    src/hooks/android/android_frame_wait_hook.cpp
    src/hooks/android/android_startup.cpp
    src/hooks/android/android_platform_stubs.cpp
  )
endif ()
if (ANDROID)
  add_library(liberty4ever SHARED ${GTA4_APP_SOURCES})
  set_target_properties(liberty4ever PROPERTIES OUTPUT_NAME main)
else ()
  add_executable(liberty4ever ${GTA4_APP_SOURCES})
endif ()
# compat first: its rex09/runtime.h stands in for the 0.9 runtime; then the
# renderer's rex09 copy (from liberty-runtime09) and the renderer sources the
# hooks share types with.
target_include_directories(
  liberty4ever BEFORE
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/compat" "${LIBERTY_SDK_DIR}/src/gpu/gta4_native/compat09/src"
)
target_include_directories(
  liberty4ever
  PRIVATE "${GTA4_GENERATED}" src src/hooks "${LIBERTY_SDK_DIR}/src"
          "${LIBERTY_SDK_DIR}/src/gpu/gta4_native"
)
target_include_directories(
  liberty4ever SYSTEM
  PRIVATE "${LIBERTY_SDK_DIR}/thirdparty/Vulkan-Headers/include" "${LIBERTY_SDK_DIR}/thirdparty/xxHash"
          "${LIBERTY_REPO_ROOT}/thirdparty/json/single_include" "${LIBERTY_REPO_ROOT}/LibertyRecompLib"
)
# 0.16's global names (u32, PPCContext) win over the 0.9 copies in the hooks.
target_compile_definitions(liberty4ever PRIVATE LIBERTY_REX09_NO_GLOBAL_NAMES VK_NO_PROTOTYPES)
# The 0.9 code is not held to 0.16's warning set while it is ported.
target_compile_options(liberty4ever PRIVATE -w)
target_link_libraries(liberty4ever PRIVATE gta4-recompiled rex::sdk liberty::runtime09 xxHash::xxhash)
if (ANDROID)
  target_link_libraries(liberty4ever PRIVATE log android)
endif ()
rexglue_apply_target_settings(liberty4ever)
rexglue_link_host_allocator(liberty4ever)
# The renderer driver module. Linked, not only loaded by name: the hooks read
# settings the renderer defines (gta4_modern_shaders, ...). 0.16's module
# loader then finds it already loaded.
target_link_libraries(liberty4ever PRIVATE rexgpu-xenos-gta4-native)
# The touch controls: the on-screen pad goes into 0.16's input system
# (rex/hid/virtual_pad.h), and the pointer service uses SDL's clock and JNI.
target_link_libraries(liberty4ever PRIVATE rexhid SDL3::SDL3)
# The game's LZX hooks use the port's persistent decoder; its source is built
# here (rexfilesystem keeps its symbols hidden) with libmspack.
target_link_libraries(liberty4ever PRIVATE mspack)
if (UNIX AND NOT APPLE)
  target_link_options(liberty4ever PRIVATE -Wl,--no-undefined)
endif ()
