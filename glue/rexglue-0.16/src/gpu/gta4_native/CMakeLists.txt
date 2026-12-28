# Liberty4Ever: the gta4_native renderer on ReXGlue 0.16 (docs/REXGLUE_UPGRADE.md,
# "Phase 3 design"). Built only with REXGLUE_GTA4_NATIVE while it is ported.
#
# The renderer and its copy of the port's 0.9 headers (compat09/rex09, renamed
# from rex:: to rex09:: so they cannot collide with 0.16) compile here first as
# an object library; the 0.16 driver module and the adapters come next.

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
target_sources(rexgpu-gta4-native-objects PRIVATE ${GTA4_NATIVE_COMPAT09_SOURCES})

target_compile_features(rexgpu-gta4-native-objects PRIVATE cxx_std_23)
set_target_properties(rexgpu-gta4-native-objects PROPERTIES POSITION_INDEPENDENT_CODE ON)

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
  PRIVATE VK_NO_PROTOTYPES FMT_HEADER_ONLY SPDLOG_FMT_EXTERNAL REXGLUE_BUILD_CONFIG="$<CONFIG>"
          GTA4_NATIVE_FONT_ASSET_ROOT="${REXGLUE_ROOT}/../../LibertyRecompLib/font_atlases"
)
# The port's 0.9 code is not held to 0.16's warning set while it is ported.
target_compile_options(rexgpu-gta4-native-objects PRIVATE -w)

# bridge016.cpp is the only 0.16-side source: it needs the 0.16 headers.
target_include_directories(rexgpu-gta4-native-objects PRIVATE "${REXGLUE_ROOT}/include"
                                                              "${PROJECT_BINARY_DIR}/include")
