#include <string_view>

#include <rex09/logging.h>
#include <rex09/system/gpu_plugin.h>

#include "graphics_system.h"

extern "C" REX_GPU_PLUGIN_EXPORT uint32_t rex_gpu_abi_version(void) {
  return rex09::system::kGpuPluginAbiVersion;
}

extern "C" REX_GPU_PLUGIN_EXPORT rex09::system::IGraphicsSystem* rex_gpu_create(
    uint32_t abi_version, const rex09::system::GpuCreateInfo* info) {
  if (abi_version != rex09::system::kGpuPluginAbiVersion) {
    REXLOG_ERROR("rexgpu-gta4-native: host requested ABI {}, plugin is ABI {}", abi_version,
                 rex09::system::kGpuPluginAbiVersion);
    return nullptr;
  }
  if (!info || info->struct_size < sizeof(rex09::system::GpuCreateInfo)) {
    REXLOG_ERROR("rexgpu-gta4-native: invalid GpuCreateInfo");
    return nullptr;
  }

  const std::string_view backend = info->backend ? info->backend : "any";
  if (backend != "any" && backend != "vulkan") {
    REXLOG_ERROR("rexgpu-gta4-native: requested backend '{}' is not supported", backend);
    return nullptr;
  }
  return new rex09::graphics::gta4_native::Gta4NativeGraphicsSystem();
}
