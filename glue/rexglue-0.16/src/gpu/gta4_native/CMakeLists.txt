# Liberty4Ever: the gta4_native renderer on ReXGlue 0.16 (docs/REXGLUE_UPGRADE.md,
# "Phase 3 design"). Built only with REXGLUE_GTA4_NATIVE while it is ported.
#
# The renderer and its copy of the port's 0.9 headers (compat09/rex09, renamed
# from rex:: to rex09:: so they cannot collide with 0.16) compile here first as
# an object library; driver016.cpp turns them into the 0.16 graphics driver
# module rexgpu-xenos-gta4-native (driver "gta4-native" of the Xenos family).

set(GTA4_NATIVE_09_THIRDPARTY "${REXGLUE_ROOT}/../rexglue-sdk-main/thirdparty")

add_library(
  rexgpu-gta4-native-objects OBJECT
  graphics_system.cpp
  core/font_atlas.cpp
  native_buffer_arena.cpp
  native_descriptor_backend.cpp
  native_frame_context.cpp
  native_gpu_attribution.cpp
  native_memory_samples.cpp
  native_performance_samples.cpp
  native_submission_lifetime.cpp
  postfx_resource_pool.cpp
  smaa_pipeline.cpp
  split_postfx_pass.cpp
  sun_shafts_pass.cpp
  temporal/fsr_vulkan.cpp
  temporal/shader_archive.cpp
  temporal/vulkan_scene.cpp
  temporal/vulkan_frame_generation.cpp
  temporal/dlss_upscaler.cpp
  temporal/dlss_frame_generation.cpp
  temporal/dlss_bootstrap.cpp
  core/options.cpp
  modern_shader_options.cpp
)
# The pure parts of the port's 0.9 SDK the renderer links against (Xenos and
# texture tables, the Vulkan host, the presenter, diagnostics), renamed to rex09.
file(GLOB_RECURSE GTA4_NATIVE_COMPAT09_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/compat09/adapters/*.cpp")
# The settings registry and the runtime functions go to liberty-runtime09 below.
set(GTA4_NATIVE_RUNTIME09_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/core/cvar.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/core/platform/env_posix.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/core/diagnostics_policy.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/adapters/runtime09.cpp"
    # Shared with the game (one transition recorder; PNG decoding for the
    # renderer's font atlas and the touch icons).
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/core/gta4_transition.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src/ui/image_decode.cpp")
list(REMOVE_ITEM GTA4_NATIVE_COMPAT09_SOURCES ${GTA4_NATIVE_RUNTIME09_SOURCES})
target_sources(rexgpu-gta4-native-objects PRIVATE ${GTA4_NATIVE_COMPAT09_SOURCES})

target_compile_features(rexgpu-gta4-native-objects PRIVATE cxx_std_23)
set_target_properties(rexgpu-gta4-native-objects PROPERTIES POSITION_INDEPENDENT_CODE ON
                                                            CXX_VISIBILITY_PRESET hidden
                                                            VISIBILITY_INLINES_HIDDEN ON)

# compat09 first: these sources include only rex09/ headers.
target_include_directories(
  rexgpu-gta4-native-objects BEFORE
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/compat09"
          "${CMAKE_CURRENT_SOURCE_DIR}/compat09/src"
          "${CMAKE_CURRENT_SOURCE_DIR}"
          "${CMAKE_CURRENT_SOURCE_DIR}/.."
)
target_include_directories(
  rexgpu-gta4-native-objects SYSTEM
  PRIVATE "${REXGLUE_ROOT}/thirdparty/Vulkan-Headers/include"
          "${REXGLUE_ROOT}/thirdparty/VulkanMemoryAllocator/include"
          "${REXGLUE_ROOT}/thirdparty/xxHash"
          "${REXGLUE_ROOT}/thirdparty/simde"
          "${REXGLUE_ROOT}/thirdparty/zstd/lib"
          "${REXGLUE_ROOT}/thirdparty/cli11/include"
          "${REXGLUE_ROOT}/thirdparty/smol-v/source"
          "${REXGLUE_ROOT}/thirdparty/glslang"
          "${REXGLUE_ROOT}/thirdparty/renderdoc"
          "${REXGLUE_ROOT}/thirdparty/stb"
          "${GTA4_NATIVE_09_THIRDPARTY}/fmt/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/spdlog/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/spirv-headers/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/spirv-tools/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/tomlplusplus/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/imgui"
          "${GTA4_NATIVE_09_THIRDPARTY}/snappy"
          "${REXGLUE_ROOT}/../../tools/FidelityFX-SDK-2.1.0/Kits/FidelityFX/api/include"
          "${REXGLUE_ROOT}/../../tools/FidelityFX-SDK-2.1.0/Kits/FidelityFX/upscalers/include"
          "${REXGLUE_ROOT}/../../LibertyRecompLib"
)
target_compile_definitions(
  rexgpu-gta4-native-objects
  # FSR 1 (EASU/RCAS) and CAS run from the checked-in shader bytecode, as on
  # 0.9 (rexui defined it there); without it the presenter only had bilinear.
  PUBLIC REX_HAS_FIDELITYFX_FSR1=1
  PRIVATE VK_NO_PROTOTYPES FMT_HEADER_ONLY SPDLOG_FMT_EXTERNAL REXGLUE_BUILD_CONFIG="$<CONFIG>"
          GTA4_NATIVE_FONT_ASSET_ROOT="${REXGLUE_ROOT}/../../LibertyRecompLib/font_atlases"
)
# The port's 0.9 code is not held to 0.16's warning set while it is ported.
target_compile_options(rexgpu-gta4-native-objects PRIVATE -w)

# bridge016.cpp is the only 0.16-side source: it needs the 0.16 headers.
target_include_directories(rexgpu-gta4-native-objects PRIVATE "${REXGLUE_ROOT}/include"
                                                              "${PROJECT_BINARY_DIR}/include")

# ---------------------------------------------------------------------------
# liberty-runtime09: the port's 0.9 settings registry (one native.toml), log
# categories, clock, folders and thread names, shared by the driver and the
# game (libmain). Its headers keep default visibility (compat09/rex09/cvar.h,
# logging/api.h, chrono/clock.h, filesystem.h, thread.h, platform/env.h,
# diagnostics/policy.h).
# ---------------------------------------------------------------------------
add_library(liberty-runtime09 SHARED ${GTA4_NATIVE_RUNTIME09_SOURCES})
add_library(liberty::runtime09 ALIAS liberty-runtime09)
rexglue_link_host_allocator(liberty-runtime09)
target_compile_features(liberty-runtime09 PRIVATE cxx_std_23)
target_include_directories(
  liberty-runtime09 BEFORE PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/compat09"
)
target_include_directories(
  liberty-runtime09 SYSTEM
  PUBLIC "${GTA4_NATIVE_09_THIRDPARTY}/fmt/include" "${GTA4_NATIVE_09_THIRDPARTY}/spdlog/include"
  PUBLIC "${REXGLUE_ROOT}/thirdparty/simde"
  PRIVATE "${REXGLUE_ROOT}/thirdparty/cli11/include"
          "${GTA4_NATIVE_09_THIRDPARTY}/tomlplusplus/include"
          "${REXGLUE_ROOT}/thirdparty/stb"
)
target_compile_definitions(liberty-runtime09 PUBLIC FMT_HEADER_ONLY SPDLOG_FMT_EXTERNAL)
target_compile_options(liberty-runtime09 PRIVATE -w)
# rexbase: the host allocator forwarders every SDK binary carries.
target_link_libraries(liberty-runtime09 PRIVATE rexbase)
if (ANDROID)
  target_link_libraries(liberty-runtime09 PRIVATE log)
endif ()
if (UNIX AND NOT APPLE)
  target_link_options(liberty-runtime09 PRIVATE -Wl,--no-undefined)
endif ()

# ---------------------------------------------------------------------------
# The game's shader tables: the recompiled shader cache (checked in) and the
# hash-specific shader overrides, compiled at build time from HLSL with DXC
# (as on 0.9, src/graphics/CMakeLists.txt of the port's SDK).
# ---------------------------------------------------------------------------
set(GTA4_NATIVE_SHADER_CACHE_ROOT "${REXGLUE_ROOT}/../../LibertyRecompLib")
set(GTA4_NATIVE_SHADER_OVERRIDE_ROOT "${GTA4_NATIVE_SHADER_CACHE_ROOT}/shader_overrides")
set(GTA4_NATIVE_SHADER_OVERRIDE_MANIFEST "${GTA4_NATIVE_SHADER_OVERRIDE_ROOT}/manifest.json")
set(GTA4_NATIVE_SHADER_OVERRIDE_COMPILER
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/gta4_shader_override_compiler.py")
set(GTA4_NATIVE_SHADER_COMMON "${GTA4_NATIVE_SHADER_OVERRIDE_ROOT}/xenos_shader_common.h")
set(GTA4_NATIVE_SHADER_OVERRIDE_CPP
    "${CMAKE_CURRENT_BINARY_DIR}/generated/gta4_native/shader_override_cache.cpp")
set(GTA4_NATIVE_SHADER_OVERRIDE_DEPFILE
    "${CMAKE_CURRENT_BINARY_DIR}/generated/gta4_native/shader_override_cache.d")
if (NOT EXISTS "${GTA4_NATIVE_SHADER_CACHE_ROOT}/shader/shader_cache.cpp")
  message(FATAL_ERROR "GTA IV native shader cache source was not found")
endif ()
if (NOT EXISTS "${GTA4_NATIVE_SHADER_OVERRIDE_MANIFEST}")
  message(FATAL_ERROR "GTA IV native shader override manifest was not found")
endif ()

find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
set(GTA4_NATIVE_DXC_EXECUTABLE "" CACHE FILEPATH "Host DXC executable for native shader overrides")
set(GTA4_NATIVE_DXC_LIBRARY_PATH "" CACHE PATH "Directory of the DXC shared library")
set(GTA4_NATIVE_GLSLANG_VALIDATOR "" CACHE FILEPATH "Host glslang validator")
set(GTA4_NATIVE_SPIRV_VAL "" CACHE FILEPATH "Host spirv-val")

set(GTA4_NATIVE_SHADER_OVERRIDE_COMMAND
    "${Python3_EXECUTABLE}" "${GTA4_NATIVE_SHADER_OVERRIDE_COMPILER}"
    --manifest "${GTA4_NATIVE_SHADER_OVERRIDE_MANIFEST}"
    --source-root "${GTA4_NATIVE_SHADER_OVERRIDE_ROOT}"
    --output "${GTA4_NATIVE_SHADER_OVERRIDE_CPP}"
    --depfile "${GTA4_NATIVE_SHADER_OVERRIDE_DEPFILE}")
if (GTA4_NATIVE_DXC_EXECUTABLE)
  list(APPEND GTA4_NATIVE_SHADER_OVERRIDE_COMMAND --dxc "${GTA4_NATIVE_DXC_EXECUTABLE}")
  if (GTA4_NATIVE_DXC_LIBRARY_PATH)
    list(APPEND GTA4_NATIVE_SHADER_OVERRIDE_COMMAND
         --dxc-library-path "${GTA4_NATIVE_DXC_LIBRARY_PATH}")
  endif ()
endif ()
if (GTA4_NATIVE_GLSLANG_VALIDATOR)
  list(APPEND GTA4_NATIVE_SHADER_OVERRIDE_COMMAND
       --glslang-validator "${GTA4_NATIVE_GLSLANG_VALIDATOR}")
endif ()
if (GTA4_NATIVE_SPIRV_VAL)
  list(APPEND GTA4_NATIVE_SHADER_OVERRIDE_COMMAND --spirv-val "${GTA4_NATIVE_SPIRV_VAL}")
endif ()

add_custom_command(
  OUTPUT "${GTA4_NATIVE_SHADER_OVERRIDE_CPP}"
  COMMAND ${GTA4_NATIVE_SHADER_OVERRIDE_COMMAND}
  DEPENDS "${GTA4_NATIVE_SHADER_OVERRIDE_MANIFEST}" "${GTA4_NATIVE_SHADER_OVERRIDE_COMPILER}"
          "${GTA4_NATIVE_SHADER_OVERRIDE_ROOT}/shader_override_cache.h"
          "${GTA4_NATIVE_SHADER_COMMON}"
  DEPFILE "${GTA4_NATIVE_SHADER_OVERRIDE_DEPFILE}"
  COMMENT "Compiling GTA IV hash-specific shader overrides"
  VERBATIM
)

# ---------------------------------------------------------------------------
# The driver module.
# ---------------------------------------------------------------------------
set(GTA4_NATIVE_ZSTD_LIB "${REXGLUE_ROOT}/thirdparty/zstd/lib")
add_library(
  rexgpu-xenos-gta4-native SHARED
  driver016.cpp
  $<TARGET_OBJECTS:rexgpu-gta4-native-objects>
  "${GTA4_NATIVE_SHADER_CACHE_ROOT}/shader/shader_cache.cpp"
  "${GTA4_NATIVE_SHADER_OVERRIDE_CPP}"
  # zstd: the encoder objects carry the common files; the decoder files are added here.
  $<TARGET_OBJECTS:zstd-compress>
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/huf_decompress.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_ddict.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_decompress.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_decompress_block.c"
  $<TARGET_OBJECTS:smolv>
)
add_library(rex::gpu-xenos-gta4-native ALIAS rexgpu-xenos-gta4-native)
rexglue_link_host_allocator(rexgpu-xenos-gta4-native)
set_target_properties(
  rexgpu-xenos-gta4-native
  PROPERTIES EXPORT_NAME gpu-xenos-gta4-native
             CXX_VISIBILITY_PRESET hidden
             C_VISIBILITY_PRESET hidden
             VISIBILITY_INLINES_HIDDEN ON
)
target_compile_features(rexgpu-xenos-gta4-native PRIVATE cxx_std_23)
target_include_directories(
  rexgpu-xenos-gta4-native
  PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/compat09" "${REXGLUE_ROOT}/include"
          "${PROJECT_BINARY_DIR}/include" "${GTA4_NATIVE_SHADER_CACHE_ROOT}"
          "${GTA4_NATIVE_ZSTD_LIB}" "${GTA4_NATIVE_ZSTD_LIB}/common"
)
target_compile_definitions(
  rexgpu-xenos-gta4-native PRIVATE REX_HAS_FIDELITYFX_FSR1=1 ZSTD_DISABLE_ASM ZSTD_LEGACY_SUPPORT=0 ZSTD_TRACE=0
                                   ZSTDLIB_VISIBILITY= ZSTDERRORLIB_VISIBILITY=
)
set_source_files_properties(
  "${GTA4_NATIVE_SHADER_CACHE_ROOT}/shader/shader_cache.cpp" "${GTA4_NATIVE_SHADER_OVERRIDE_CPP}"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/huf_decompress.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_ddict.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_decompress.c"
  "${GTA4_NATIVE_ZSTD_LIB}/decompress/zstd_decompress_block.c"
  PROPERTIES COMPILE_OPTIONS "-w"
)
target_link_libraries(rexgpu-xenos-gta4-native PRIVATE rexbase rexgpu xxHash::xxhash liberty-runtime09)
if (ANDROID)
  target_link_libraries(rexgpu-xenos-gta4-native PRIVATE android log dl)
endif ()
if (UNIX AND NOT APPLE)
  target_link_options(rexgpu-xenos-gta4-native PRIVATE -Wl,--no-undefined)
endif ()
