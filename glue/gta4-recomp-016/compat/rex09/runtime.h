/**
 * @file        rex09/runtime.h
 * @brief       Liberty4Ever: the 0.9 runtime as the game hooks see it, on ReXGlue 0.16
 *
 * The 0.9 hooks reach the engine through rex::Runtime::instance() (renamed
 * rex09:: by tools/rexglue016/port_game_source.py). On 0.16 there is no such
 * object; this facade gives the hooks the few things they ask it for, backed
 * by 0.16:
 *   - memory(): the title's 0.16 GuestAddressSpace, which has the same calls
 *     the hooks make on 0.9's memory (LookupHeap + QueryRangeAccess,
 *     SystemHeapAlloc/SystemHeapFree, TranslateVirtual);
 *   - graphics_system(): the 0.9 graphics interface, whose title commands go
 *     to the gta4-native driver module (src/renderer_bridge016.*);
 *   - display_window(): the physical size of the app's window;
 *   - kernel_state(): memory() again, for REX_KERNEL_STATE()->memory();
 *   - user_data_root(): the app folder (the 0.9 folder, LibertyRecomp).
 * More accessors are added as more hooks move over.
 */
#pragma once

#include <cstdint>
#include <filesystem>

#include <rex/kernel/heap.h>
#include <rex09/system/interfaces/graphics.h>

namespace rex::kernel {
class TitleRuntime;
}  // namespace rex::kernel

namespace rex09 {

namespace system {
class FunctionDispatcher;
}  // namespace system

namespace input {
class InputSystem;
InputSystem* GetInputSystem();
}  // namespace input

/** The physical size of the app window, as 0.9's display window reported it. */
class DisplayWindow {
 public:
  uint32_t GetActualPhysicalWidth() const;
  uint32_t GetActualPhysicalHeight() const;
};

class KernelStateView {
 public:
  ::rex::kernel::GuestAddressSpace* memory() const;
};

class Runtime {
 public:
  /** Null before the title runs. */
  static Runtime* instance();

  /** The title's guest memory; null before a guest thread has run. */
  ::rex::kernel::GuestAddressSpace* memory() const;
  system::IGraphicsSystem* graphics_system() const;
  DisplayWindow* display_window() const;
  KernelStateView* kernel_state() const;
  const std::filesystem::path& user_data_root() const;
  /** The 0.9 input system facade (rex09/input/input_system.h). */
  input::InputSystem* input_system() const { return input::GetInputSystem(); }
  /** Thunks for native functions (rex09/system/function_dispatcher.h). */
  system::FunctionDispatcher* function_dispatcher() const;
};

}  // namespace rex09

#ifndef REX_KERNEL_STATE
#define REX_KERNEL_STATE() (::rex09::Runtime::instance() ? ::rex09::Runtime::instance()->kernel_state() : nullptr)
#endif

namespace liberty::runtime {

/** Set by the app: the folder 0.9 called the user data root. */
void SetUserDataRoot(const std::filesystem::path& root);

/** Set by the app: reads the window's physical size (0 when there is no window). */
using WindowSizeFn = void (*)(uint32_t& width, uint32_t& height);
void SetWindowSizeSource(WindowSizeFn source);

/** Set by the app when the title launches and stops. */
void SetTitleRunning(bool running);

/** Set by the app while the title runs (null after): for the function dispatcher facade. */
void SetTitleRuntime(::rex::kernel::TitleRuntime* title);

}  // namespace liberty::runtime
