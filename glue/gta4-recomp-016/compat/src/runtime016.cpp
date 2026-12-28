/**
 * @file        compat/src/runtime016.cpp
 * @brief       Liberty4Ever: the rex09::Runtime facade for the game hooks on ReXGlue 0.16
 */
#include <rex09/runtime.h>
#include <rex09/system/function_dispatcher.h>

#include <rex/kernel/title_runtime.h>

#include <atomic>

#include <rex/kernel/thread_state.h>

#include "renderer_bridge016.h"

namespace liberty::runtime {
namespace {

std::filesystem::path g_user_data_root;
std::atomic<WindowSizeFn> g_window_size{nullptr};
std::atomic<bool> g_title_running{false};
std::atomic<::rex::kernel::GuestAddressSpace*> g_memory{nullptr};

// The 0.9 graphics interface, with the title commands going to the renderer.
class GraphicsBridge final : public rex09::system::IGraphicsSystem {
 public:
  rex09::X_STATUS SetupPresentation(rex09::ui::WindowedAppContext*) override { return 0; }
  rex09::X_STATUS SetupGuestGpu(rex09::runtime::FunctionDispatcher*,
                                rex09::system::KernelState*) override {
    return 0;
  }
  bool has_presentation() const override { return true; }
  uint32_t GetTitleCommandAbi(uint32_t title_id) const override {
    return liberty::renderer::GetTitleCommandAbi(title_id);
  }
  bool SubmitTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                          size_t command_size) override {
    return liberty::renderer::SubmitTitleCommand(title_id, abi_version, command, command_size);
  }
  bool ExecuteTitleCommand(uint32_t title_id, uint32_t abi_version, const void* command,
                           size_t command_size, void* result, size_t result_size) override {
    return liberty::renderer::ExecuteTitleCommand(title_id, abi_version, command, command_size,
                                                  result, result_size);
  }
  void InitializeShaderStorage(const std::filesystem::path& cache_root, uint32_t title_id,
                               bool blocking) override {
    liberty::renderer::InitializeShaderStorage(cache_root, title_id, blocking);
  }
  void Shutdown() override {}
};

GraphicsBridge g_graphics;
rex09::DisplayWindow g_window;
rex09::KernelStateView g_kernel_state;
rex09::Runtime g_runtime;

}  // namespace

void SetUserDataRoot(const std::filesystem::path& root) {
  g_user_data_root = root;
}

void SetWindowSizeSource(WindowSizeFn source) {
  g_window_size.store(source, std::memory_order_release);
}

namespace {
std::atomic<::rex::kernel::TitleRuntime*> g_title{nullptr};
}  // namespace

void SetTitleRuntime(::rex::kernel::TitleRuntime* title) {
  g_title.store(title, std::memory_order_release);
}

void SetTitleRunning(bool running) {
  g_title_running.store(running, std::memory_order_release);
  if (!running) {
    g_memory.store(nullptr, std::memory_order_release);
  }
}

}  // namespace liberty::runtime

namespace rex09 {

uint32_t DisplayWindow::GetActualPhysicalWidth() const {
  uint32_t width = 0;
  uint32_t height = 0;
  if (auto source = liberty::runtime::g_window_size.load(std::memory_order_acquire)) {
    source(width, height);
  }
  return width;
}

uint32_t DisplayWindow::GetActualPhysicalHeight() const {
  uint32_t width = 0;
  uint32_t height = 0;
  if (auto source = liberty::runtime::g_window_size.load(std::memory_order_acquire)) {
    source(width, height);
  }
  return height;
}

::rex::kernel::GuestAddressSpace* KernelStateView::memory() const {
  return Runtime::instance() ? Runtime::instance()->memory() : nullptr;
}

Runtime* Runtime::instance() {
  return liberty::runtime::g_title_running.load(std::memory_order_acquire)
             ? &liberty::runtime::g_runtime
             : nullptr;
}

::rex::kernel::GuestAddressSpace* Runtime::memory() const {
  // The title has one address space; learn it from the first guest thread
  // that asks, so host threads can use it afterwards too.
  if (auto* known = liberty::runtime::g_memory.load(std::memory_order_acquire)) {
    return known;
  }
  ::rex::kernel::ThreadState* thread = ::rex::kernel::ThreadState::Get();
  ::rex::kernel::GuestAddressSpace* memory = thread ? thread->GetAddressSpace() : nullptr;
  if (memory) {
    liberty::runtime::g_memory.store(memory, std::memory_order_release);
  }
  return memory;
}

system::IGraphicsSystem* Runtime::graphics_system() const {
  return &liberty::runtime::g_graphics;
}

DisplayWindow* Runtime::display_window() const {
  return &liberty::runtime::g_window;
}

KernelStateView* Runtime::kernel_state() const {
  return &liberty::runtime::g_kernel_state;
}

const std::filesystem::path& Runtime::user_data_root() const {
  return liberty::runtime::g_user_data_root;
}

}  // namespace rex09

namespace liberty::xam016 {
// achievements016.cpp (0.16 XAM headers only: they clash with the 0.9 ones).
bool HasAchievement(::rex::kernel::TitleRuntime& title, uint32_t id);
void UnlockAchievement(::rex::kernel::TitleRuntime& title, uint32_t id);
}  // namespace liberty::xam016

namespace rex09 {

system::FunctionDispatcher* Runtime::function_dispatcher() const {
  static system::FunctionDispatcher dispatcher;
  return &dispatcher;
}

::PPCFunc* system::FunctionDispatcher::GetFunction(uint32_t guest_address) {
  auto* title = liberty::runtime::g_title.load(std::memory_order_acquire);
  if (!title) {
    return nullptr;
  }
  auto function = title->FindFunction(guest_address);
  return function ? *function : nullptr;
}

const void* AchievementsView::FindAchievement(uint32_t id) const {
  auto* title = liberty::runtime::g_title.load(std::memory_order_acquire);
  if (!title) {
    return nullptr;
  }
  return liberty::xam016::HasAchievement(*title, id) ? this : nullptr;
}

AchievementsView& KernelStateView::achievements() const {
  static AchievementsView view;
  return view;
}

void KernelStateView::UnlockAchievement(uint32_t id) const {
  if (auto* title = liberty::runtime::g_title.load(std::memory_order_acquire)) {
    liberty::xam016::UnlockAchievement(*title, id);
  }
}

UserProfileView* KernelStateView::user_profile() const {
  static UserProfileView profile;
  return &profile;
}

uint32_t system::FunctionDispatcher::AllocateThunk(::PPCFunc* func, uint32_t caller_address) {
  (void)caller_address;  // 0.16 uses the game's own pool
  auto* title = liberty::runtime::g_title.load(std::memory_order_acquire);
  if (!title || !func) {
    return 0;
  }
  auto address = title->AllocateThunk(func);
  return address ? *address : 0;
}

}  // namespace rex09
