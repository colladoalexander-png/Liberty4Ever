/**
 * @file        renderer_bridge016.h
 * @brief       Liberty4Ever: the game's calls into the gta4-native renderer on ReXGlue 0.16
 *
 * On 0.9 the hooks called the renderer through the 0.9 graphics system
 * (graphics->GetTitleCommandAbi(...), SubmitTitleCommand, ExecuteTitleCommand,
 * InitializeShaderStorage). On 0.16 the renderer is the driver module
 * librexgpu-xenos-gta4-native.so, which exports the same entry points as C
 * functions (src/gpu/gta4_native/compat09/bridge016.h). These wrappers find
 * them in the loaded module; before it is loaded they answer like a renderer
 * that takes no commands (ABI 0, false), which the hooks already handle.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>

#include <rex09/ui/guest_output_transform.h>

namespace liberty::renderer {

uint32_t GetTitleCommandAbi(uint32_t title_id);
bool SubmitTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                        size_t command_size);
bool ExecuteTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                         size_t command_size, void* result, size_t result_size);
void InitializeShaderStorage(const std::filesystem::path& cache_root, uint32_t title_id,
                             bool blocking);

/**
 * Gives the renderer the title's guest memory. Virtual addresses use the
 * arithmetic recompiled code uses (base + address + the 0xE0000000 page
 * offset). A physical address is read through the 0xA0000000 view, which maps
 * the same 512 MB of physical memory. Called when the title launches.
 */
bool AttachGuestMemory(uint8_t* virtual_membase);

/** Where the game's picture is on the screen, for the touch controls. False before it is known. */
bool GetGuestOutputTransform(rex09::ui::GuestOutputTransform& out);

/**
 * An RGBA8 texture the ImGui overlays can draw (a touch button icon): handle()
 * is its ImTextureID. Made on the UI thread; null before the renderer runs.
 */
class OverlayTexture {
 public:
  static std::unique_ptr<OverlayTexture> Create(uint32_t width, uint32_t height,
                                                const uint8_t* rgba);
  ~OverlayTexture();
  OverlayTexture(const OverlayTexture&) = delete;
  OverlayTexture& operator=(const OverlayTexture&) = delete;

  void* handle() const { return handle_; }
  uint32_t width() const { return width_; }
  uint32_t height() const { return height_; }

 private:
  OverlayTexture(void* handle, uint32_t width, uint32_t height)
      : handle_(handle), width_(width), height_(height) {}
  void* handle_;
  uint32_t width_;
  uint32_t height_;
};

}  // namespace liberty::renderer
