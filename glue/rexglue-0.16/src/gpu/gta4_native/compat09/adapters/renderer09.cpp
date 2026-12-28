/**
 * @file        adapters/renderer09.cpp
 * @brief       Liberty4Ever: the rex09 side of the renderer entry points in bridge016.h
 *
 * Owns the port's renderer (Gta4NativeGraphicsSystem), its presenter and a
 * small window object that turns the ANativeWindow handed over by 0.16 into
 * the 0.9 surface the presenter expects. The 0.16 present thread drives it:
 * it waits for the presenter to ask for a paint, then paints and presents.
 * Includes only rex09 headers; driver016.cpp is the 0.16 side.
 */
#include "bridge016.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>

#include <android/native_window.h>

#include <rex09/ui/presenter.h>
#include <rex09/ui/surface_android.h>
#include <rex09/ui/window.h>
#include <rex09/ui/windowed_app_context.h>

#include "graphics_system.h"
#include "overlay09.h"

namespace {

using rex09::graphics::gta4_native::Gta4NativeGraphicsSystem;
using rex09::ui::Surface;
using rex09::ui::Window;
using rex09::ui::WindowedAppContext;

class DriverAppContext final : public WindowedAppContext {
 protected:
  void NotifyUILoopOfPendingFunctions() override {}
  void PlatformQuitFromUIThread() override {}
};

class DriverWindow final : public Window {
 public:
  explicit DriverWindow(WindowedAppContext& app_context)
      : Window(app_context, "Liberty4Ever", 1280, 720) {}

  ~DriverWindow() override {
    EnterDestructor();
    if (native_window_) {
      ANativeWindow_release(native_window_);
    }
  }

  // Replaces the native window; null drops it (the app is in the background).
  void SetNativeWindow(ANativeWindow* window, uint32_t width, uint32_t height) {
    if (window == native_window_) {
      Resize(width, height);
      return;
    }
    // Detach the presenter from the old surface while the old window is still referenced.
    OnSurfaceChanged(false);
    if (native_window_) {
      ANativeWindow_release(native_window_);
    }
    native_window_ = window;
    if (native_window_) {
      ANativeWindow_acquire(native_window_);
      if (!width || !height) {
        width = uint32_t(std::max(0, ANativeWindow_getWidth(native_window_)));
        height = uint32_t(std::max(0, ANativeWindow_getHeight(native_window_)));
      }
      Resize(width, height);
      OnSurfaceChanged(true);
    }
  }

  void Resize(uint32_t width, uint32_t height) {
    if (!width || !height) {
      return;
    }
    WindowDestructionReceiver destruction_receiver(this);
    OnActualSizeUpdate(width, height, destruction_receiver);
  }

  bool HasSurface() const { return native_window_ != nullptr; }

  // Waits for a paint request (immediate or timed) for up to timeout_ms.
  bool WaitForPaint(uint32_t timeout_ms) {
    std::unique_lock lock(mutex_);
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeout_ms);
    for (;;) {
      if (paint_requested_) {
        return true;
      }
      const auto now = std::chrono::steady_clock::now();
      if (paint_deadline_ && *paint_deadline_ <= now) {
        paint_deadline_.reset();
        paint_requested_ = true;
        return true;
      }
      if (now >= deadline) {
        return false;
      }
      auto wake = deadline;
      if (paint_deadline_) {
        wake = std::min(wake, *paint_deadline_);
      }
      cv_.wait_until(lock, wake);
    }
  }

  // Consumes a pending paint request.
  bool TakePaintRequest() {
    std::lock_guard lock(mutex_);
    if (!paint_requested_ && paint_deadline_ &&
        *paint_deadline_ <= std::chrono::steady_clock::now()) {
      paint_deadline_.reset();
      paint_requested_ = true;
    }
    const bool requested = paint_requested_;
    paint_requested_ = false;
    return requested;
  }

  void Paint() { OnPaint(); }

 protected:
  bool OpenImpl() override { return true; }
  void RequestCloseImpl() override {}

  std::unique_ptr<Surface> CreateSurfaceImpl(Surface::TypeFlags allowed_types) override {
    if (!native_window_ || !(allowed_types & Surface::kTypeFlag_AndroidNativeWindow)) {
      return nullptr;
    }
    return std::make_unique<rex09::ui::AndroidNativeWindowSurface>(native_window_);
  }

  void RequestPaintImpl() override {
    {
      std::lock_guard lock(mutex_);
      paint_requested_ = true;
    }
    cv_.notify_all();
  }

  void RequestPaintAfterNanosecondsImpl(uint64_t delay_ns) override {
    {
      std::lock_guard lock(mutex_);
      const auto when = std::chrono::steady_clock::now() + std::chrono::nanoseconds(delay_ns);
      if (!paint_deadline_ || when < *paint_deadline_) {
        paint_deadline_ = when;
      }
    }
    cv_.notify_all();
  }

  void RequestPaintAfterImpl(uint32_t delay_ms) override {
    RequestPaintAfterNanosecondsImpl(uint64_t(delay_ms) * 1'000'000);
  }

 private:
  ANativeWindow* native_window_ = nullptr;
  std::mutex mutex_;
  std::condition_variable cv_;
  bool paint_requested_ = false;
  std::optional<std::chrono::steady_clock::time_point> paint_deadline_;
};

std::atomic<Gta4NativeGraphicsSystem*> g_active_renderer{nullptr};
// The overlay drawer of the active renderer, for the texture exports.
std::mutex g_overlay_mutex;
liberty016::OverlayDrawer* g_active_overlay = nullptr;

}  // namespace

namespace liberty016 {

struct Renderer {
  DriverAppContext app_context;
  std::unique_ptr<Gta4NativeGraphicsSystem> graphics;
  std::unique_ptr<DriverWindow> window;
  OverlayDrawerPtr overlay;
};

Renderer* CreateRenderer() {
  auto renderer = std::make_unique<Renderer>();
  renderer->graphics = std::make_unique<Gta4NativeGraphicsSystem>();
  if (XFAILED(renderer->graphics->SetupPresentation(&renderer->app_context)) ||
      !renderer->graphics->presenter()) {
    renderer->graphics->Shutdown();
    return nullptr;
  }
  renderer->window = std::make_unique<DriverWindow>(renderer->app_context);
  if (!renderer->window->Open()) {
    renderer->window.reset();
    renderer->graphics->Shutdown();
    return nullptr;
  }
  renderer->window->SetPresenter(renderer->graphics->presenter());
  renderer->overlay = CreateOverlayDrawer();
  AttachOverlayDrawer(renderer->overlay.get(), renderer->graphics->provider(),
                      renderer->graphics->presenter());
  {
    std::lock_guard lock(g_overlay_mutex);
    g_active_overlay = renderer->overlay.get();
  }
  g_active_renderer.store(renderer->graphics.get(), std::memory_order_release);
  return renderer.release();
}

void DestroyRenderer(Renderer* renderer) {
  if (!renderer) {
    return;
  }
  Gta4NativeGraphicsSystem* expected = renderer->graphics.get();
  g_active_renderer.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
  {
    std::lock_guard lock(g_overlay_mutex);
    if (g_active_overlay == renderer->overlay.get()) {
      g_active_overlay = nullptr;
    }
  }
  DetachOverlayDrawer(renderer->overlay.get());
  renderer->overlay.reset();
  if (renderer->window) {
    renderer->window->SetPresenter(nullptr);
  }
  if (renderer->graphics) {
    renderer->graphics->Shutdown();
  }
  renderer->window.reset();
  renderer->graphics.reset();
  delete renderer;
}

bool SetRendererSurface(Renderer* renderer, void* native_window, uint32_t width,
                        uint32_t height) {
  if (!renderer || !renderer->window) {
    return false;
  }
  renderer->window->SetNativeWindow(static_cast<ANativeWindow*>(native_window), width, height);
  return true;
}

void ResizeRendererSurface(Renderer* renderer, uint32_t width, uint32_t height) {
  if (renderer && renderer->window) {
    renderer->window->Resize(width, height);
  }
}

bool AttachRendererTitle(Renderer* renderer) {
  return renderer && renderer->graphics && XSUCCEEDED(renderer->graphics->SetupGuestGpu016());
}

bool WaitForRendererPaint(Renderer* renderer, uint32_t timeout_ms) {
  return renderer && renderer->window && renderer->window->WaitForPaint(timeout_ms);
}

bool BeginRendererPresent(Renderer* renderer) {
  return renderer && renderer->window && renderer->window->HasSurface() &&
         renderer->window->TakePaintRequest();
}

void RenderRendererOverlays(Renderer* renderer, void* imgui_draw_data) {
  if (renderer && imgui_draw_data) {
    SetOverlayFrame(renderer->overlay.get(), *static_cast<ImDrawData*>(imgui_draw_data));
  }
}

void EndRendererPresent(Renderer* renderer) {
  if (renderer && renderer->window) {
    renderer->window->Paint();
  }
  if (renderer) {
    EndOverlayFrame(renderer->overlay.get());
  }
}

}  // namespace liberty016

extern "C" {

uint32_t liberty_gta4_native_title_command_abi(uint32_t title_id) {
  Gta4NativeGraphicsSystem* graphics = g_active_renderer.load(std::memory_order_acquire);
  return graphics ? graphics->GetTitleCommandAbi(title_id) : 0;
}

bool liberty_gta4_native_submit_title_command(uint32_t title_id, uint32_t abi_version,
                                              const void* command, size_t command_size) {
  Gta4NativeGraphicsSystem* graphics = g_active_renderer.load(std::memory_order_acquire);
  return graphics && graphics->SubmitTitleCommand(title_id, abi_version, command, command_size);
}

bool liberty_gta4_native_execute_title_command(uint32_t title_id, uint32_t abi_version,
                                               const void* command, size_t command_size,
                                               void* result, size_t result_size) {
  Gta4NativeGraphicsSystem* graphics = g_active_renderer.load(std::memory_order_acquire);
  return graphics && graphics->ExecuteTitleCommand(title_id, abi_version, command, command_size,
                                                   result, result_size);
}

void liberty_gta4_native_initialize_shader_storage(const char* cache_root, uint32_t title_id,
                                                   bool blocking) {
  Gta4NativeGraphicsSystem* graphics = g_active_renderer.load(std::memory_order_acquire);
  if (graphics && cache_root) {
    graphics->InitializeShaderStorage(
        std::filesystem::path(cache_root), title_id, blocking);  // UTF-8 on Android
  }
}

void liberty_gta4_native_set_guest_translation(liberty016::TranslateFn virtual_fn,
                                               liberty016::TranslateFn physical_fn) {
  liberty016::SetGuestTranslation(virtual_fn, physical_fn);
}

bool liberty_gta4_native_guest_output_transform(void* out, size_t out_size) {
  Gta4NativeGraphicsSystem* graphics = g_active_renderer.load(std::memory_order_acquire);
  if (!graphics || !graphics->presenter() || !out ||
      out_size != sizeof(rex09::ui::GuestOutputTransform)) {
    return false;
  }
  *static_cast<rex09::ui::GuestOutputTransform*>(out) =
      graphics->presenter()->GetGuestOutputTransform();
  return true;
}

void* liberty_gta4_native_create_overlay_texture(uint32_t width, uint32_t height,
                                                 const uint8_t* rgba) {
  std::lock_guard lock(g_overlay_mutex);
  return liberty016::CreateOverlayTexture(g_active_overlay, width, height, rgba);
}

void liberty_gta4_native_destroy_overlay_texture(void* texture) {
  std::lock_guard lock(g_overlay_mutex);
  liberty016::DestroyOverlayTexture(g_active_overlay, texture);
}

}  // extern "C"
