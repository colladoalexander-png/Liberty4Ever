/**
 * @file        driver016.cpp
 * @brief       Liberty4Ever: the port's GTA IV renderer as a ReXGlue 0.16 graphics driver
 *
 * The renderer does not emulate the Xenos GPU: the game's hooks send it title
 * commands that it draws with Vulkan. On 0.9 it replaced the whole graphics
 * system; on 0.16 it is the graphics driver "gta4-native" of the Xenos family
 * (module rexgpu-xenos-gta4-native). It takes the native window and the
 * present thread from 0.16 and hands both to the renderer through
 * compat09/bridge016.h. This file includes only 0.16 headers.
 *
 * The Xenos-facing calls are answered without emulation, the same as on 0.9:
 * the game's command stream is not executed, its hooks drive the renderer.
 */
#include <array>
#include <memory>
#include <span>

#include <rex/driver.h>
#include <rex/driver_module.h>
#include <rex/driver_registration.h>
#include <rex/gpu/xenos_graphics_driver.h>
#include <rex/logging/log_category.h>
#include <rex/result.h>

#include "bridge016.h"

namespace rex::gpu::gta4_native {
namespace {

class Gta4NativeGraphicsDriver final : public IXenosGraphicsDriver {
 public:
  ~Gta4NativeGraphicsDriver() override { Shutdown(); }

  std::string_view GetName() const override { return "gta4-native"; }

  [[nodiscard]] Result<void> Initialize(IDriverContext& context) override {
    (void)context;
    renderer_ = liberty016::CreateRenderer();
    if (!renderer_) {
      return Err(ErrorCategory::kModule,
                 "the gta4-native renderer could not create its Vulkan presenter");
    }
    REXGPU_INFO("gta4-native: renderer created");
    return {};
  }

  void Shutdown() override {
    if (renderer_) {
      liberty016::DestroyRenderer(renderer_);
      renderer_ = nullptr;
    }
  }

  [[nodiscard]] Result<void> SetSurface(const NativeWindow& window) override {
    if (!renderer_) {
      return Err(ErrorCategory::kModule, "the gta4-native renderer is not initialized");
    }
    if (window.type != NativeWindow::Type::kAndroid && window.type != NativeWindow::Type::kNone) {
      return Err(ErrorCategory::kPlatform, "the gta4-native renderer presents on Android only");
    }
    if (!liberty016::SetRendererSurface(renderer_, window.window, 0, 0)) {
      return Err(ErrorCategory::kModule, "the gta4-native renderer did not take the window");
    }
    return {};
  }

  [[nodiscard]] Result<void> AttachTitle(const TitleInfo& info, IPhysicalMemory& memory,
                                         IPhysicalWriteWatch& watch,
                                         IGuestInterrupts& interrupts) override {
    (void)memory;
    (void)watch;
    (void)interrupts;
    // Guest translation is set by the game from its 0.16 address space
    // (liberty_gta4_native_set_guest_translation) before it sends commands.
    if (!liberty016::AttachRendererTitle(renderer_)) {
      return Err(ErrorCategory::kModule, "the gta4-native renderer could not start");
    }
    REXGPU_INFO("gta4-native: title {:08X} attached", info.title_id);
    return {};
  }

  FrameStatus WaitForFrame(u32 timeout_ms) override {
    return FrameStatus{liberty016::WaitForRendererPaint(renderer_, timeout_ms)};
  }

  void ResizeSurface(u32 width, u32 height) override {
    liberty016::ResizeRendererSurface(renderer_, width, height);
  }

  [[nodiscard]] bool BeginPresent() override {
    return liberty016::BeginRendererPresent(renderer_);
  }

  void EndPresent() override { liberty016::EndRendererPresent(renderer_); }

  // 0.16's ImGui overlays (the touch controls, dialogs): drawn by the port's
  // presenter with the next paint, as the 0.9 ImGui drawer did (overlay09.cpp).
  void RenderOverlays(ImDrawData& draw_data) override {
    liberty016::RenderRendererOverlays(renderer_, &draw_data);
  }

  // Xenos: the game's command stream is not executed (see the file comment).
  void InitializeRingBuffer(u32 address, u32 size_log2) override {
    (void)address;
    (void)size_log2;
  }
  void EnableReadPointerWriteBack(u32 address, u32 block_size_log2) override {
    (void)address;
    (void)block_size_log2;
  }
  u32 ReadRegister(u32 index) override {
    (void)index;
    return 0;
  }
  void WriteRegister(u32 index, u32 value) override {
    (void)index;
    (void)value;
  }

 private:
  liberty016::Renderer* renderer_ = nullptr;
};

std::unique_ptr<IDriver> CreateDriver() {
  return std::make_unique<Gta4NativeGraphicsDriver>();
}

constexpr std::array<DriverRegistration, 1> kDrivers = {DriverRegistration{
    DriverType::kGraphics, "gta4-native", GraphicsFamily::kXenos, &CreateDriver}};

}  // namespace

class Gta4NativeProvider final : public Module, public IDriverModule {
 public:
  REX_MODULE_NAME("rexgpu-xenos-gta4-native")
  REX_SERVES(::rex::IDriverModule)

  [[nodiscard]] Result<void> Connect(IInterfaceFactory& factory) override {
    (void)factory;
    return {};
  }
  void Disconnect() override {}
  std::span<const DriverRegistration> GetDrivers() const override { return kDrivers; }
};

}  // namespace rex::gpu::gta4_native

REX_DECLARE_MODULE(rex::gpu::gta4_native::Gta4NativeProvider)
