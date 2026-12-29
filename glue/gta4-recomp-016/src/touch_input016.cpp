/**
 * @file        touch_input016.cpp
 * @brief       Liberty4Ever: the touch controls' input on ReXGlue 0.16
 *
 * On 0.9 the SDL input driver fed the port's absolute pointer service (every
 * finger, the window size, where the game's picture is, focus) and the input
 * system merged the touch controls' pad into the controller the title reads.
 * On 0.16:
 *  - a UI event listener feeds the pointer service from 0.16's touch events
 *    (device, finger, pixels, pressure, time), focus and resize events, with
 *    the picture placement taken from the port's renderer;
 *  - the touch pad (the gamepad the touch controls build, plus the keyboard
 *    compatibility keys the virtual controller publishes) is merged into the
 *    title's pad by 0.16's input system (rex/hid/virtual_pad.h), with phone
 *    vibration when no controller takes it.
 * Touches are ignored while a 0.16 dialog that wants exclusive input is open,
 * as 0.9 ignored them under a modal ImGui dialog.
 */
#include "touch_input016.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>

#include <rex/hid/virtual_pad.h>
#include <rex/input_keys.h>
#include <rex/ui/ui_event.h>
#include <rex/ui/ui_system.h>

#include <rex09/input/absolute_pointer.h>
#include <rex09/input/input.h>
#include <rex09/input/mnk/controller_compatibility.h>
#include <rex09/input/pointer_clock.h>

#include "renderer_bridge016.h"

#if defined(__ANDROID__)
#include <SDL3/SDL_stdinc.h>
#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#endif

namespace liberty {
namespace {

namespace in09 = rex09::input;

// The window's safe area in the same pixels as width x height, as 0.9 fed it
// (WindowSDL::RefreshPhysicalSafeArea): SDL's safe area leaves out the display
// cutout and Android's system-gesture edges (about 79 px at the top of a
// landscape S24 Ultra even with the bars hidden). The touch HUD places the
// top minimap and the help text from it.
bool ReadSafeArea(uint32_t width, uint32_t height, int32_t& x, int32_t& y, int32_t& w,
                  int32_t& h) {
#if defined(__ANDROID__)
  int count = 0;
  SDL_Window** windows = SDL_GetWindows(&count);
  SDL_Window* window = windows && count > 0 ? windows[0] : nullptr;
  SDL_free(windows);
  SDL_Rect area{};
  int logical_w = 0;
  int logical_h = 0;
  if (!window || !SDL_GetWindowSafeArea(window, &area) ||
      !SDL_GetWindowSize(window, &logical_w, &logical_h) || logical_w <= 0 || logical_h <= 0 ||
      area.w <= 0 || area.h <= 0) {
    return false;
  }
  const double sx = double(width) / logical_w;
  const double sy = double(height) / logical_h;
  const double left = std::ceil(area.x * sx);
  const double top = std::ceil(area.y * sy);
  const double right = std::min(std::floor((area.x + area.w) * sx), double(width));
  const double bottom = std::min(std::floor((area.y + area.h) * sy), double(height));
  if (right <= left || bottom <= top) {
    return false;
  }
  x = int32_t(left);
  y = int32_t(top);
  w = int32_t(right - left);
  h = int32_t(bottom - top);
  return true;
#else
  (void)width;
  (void)height;
  (void)x;
  (void)y;
  (void)w;
  (void)h;
  return false;
#endif
}

uint64_t SourceNowNs() {
#if defined(__ANDROID__)
  return SDL_GetTicksNS();  // 0.16's SDL touch timestamps use SDL's clock
#else
  return in09::PointerMonotonicNanoseconds();
#endif
}

class TouchListener final : public rex::ui::IUIEventListener {
 public:
  TouchListener(rex::ui::IUISystem& ui, WindowSizeFn window_size)
      : ui_(ui), window_size_(window_size) {}

  void OnUIEvent(const rex::ui::UIEvent& event) override {
    using Type = rex::ui::UIEvent::Type;
    switch (event.GetType()) {
      case Type::kTouch:
        if (const auto* touch = event.As<rex::ui::TouchEvent>()) {
          OnTouch(*touch);
        }
        break;
      case Type::kFocus: {
        const uint64_t now = in09::PointerMonotonicNanoseconds();
        in09::GetAbsolutePointerService().SetFocused(ui_.IsFocused(), now);
        RefreshPresentation(now);
        break;
      }
      case Type::kResize:
      case Type::kDPIChanged:
      case Type::kOpened:
        RefreshPresentation(in09::PointerMonotonicNanoseconds());
        break;
      case Type::kMinimized:
        in09::GetAbsolutePointerService().SetFocused(false, in09::PointerMonotonicNanoseconds());
        break;
      default:
        break;
    }
  }

  void OnInputEvent(rex::InputEvent& event) override { (void)event; }

  void RefreshPresentation(uint64_t timestamp_ns) {
    uint32_t width = 0;
    uint32_t height = 0;
    if (!window_size_ || !window_size_(width, height) || !width || !height) {
      return;
    }
    auto& service = in09::GetAbsolutePointerService();
    service.SetLogicalSize(float(width), float(height), timestamp_ns);
    rex09::ui::GuestOutputTransform transform;
    if (!renderer::GetGuestOutputTransform(transform)) {
      transform = {};
    }
    // 0.16's UI reports no safe area, so it is read from SDL; without one the
    // whole window is the safe area.
    int32_t safe_x = 0;
    int32_t safe_y = 0;
    int32_t safe_w = int32_t(width);
    int32_t safe_h = int32_t(height);
    if (!ReadSafeArea(width, height, safe_x, safe_y, safe_w, safe_h)) {
      safe_x = 0;
      safe_y = 0;
      safe_w = int32_t(width);
      safe_h = int32_t(height);
    }
    service.UpdatePresentation(transform, safe_x, safe_y, safe_w, safe_h, timestamp_ns);
  }

 private:
  void OnTouch(const rex::ui::TouchEvent& event) {
    in09::AbsolutePointerPhase phase;
    switch (event.GetAction()) {
      case rex::ui::TouchEvent::Action::kDown:
        phase = in09::AbsolutePointerPhase::kDown;
        break;
      case rex::ui::TouchEvent::Action::kMove:
        phase = in09::AbsolutePointerPhase::kMove;
        break;
      case rex::ui::TouchEvent::Action::kUp:
        phase = in09::AbsolutePointerPhase::kUp;
        break;
      case rex::ui::TouchEvent::Action::kCancel:
        phase = in09::AbsolutePointerPhase::kCancel;
        break;
      default:
        return;
    }
    const uint64_t timestamp = in09::RebasePointerTimestamp(
        event.GetTimestampNs(), SourceNowNs(), in09::PointerMonotonicNanoseconds());
    RefreshPresentation(timestamp);
    in09::GetAbsolutePointerService().SubmitPointer(event.GetDeviceID(), event.GetPointerID(),
                                                    phase, event.GetX(), event.GetY(),
                                                    event.GetPressure(), timestamp);
  }

  rex::ui::IUISystem& ui_;
  WindowSizeFn window_size_;
};

TouchListener* g_listener = nullptr;
rex::ScopeGuard g_listener_guard;

// The 0.9 merge: the touch controls' pad, then the virtual controller's
// keyboard compatibility keys (buttons ORed, larger trigger, stick pushed further).
bool ReadTouchPad(rex::u32 user, rex::hid::PadState* out) noexcept {
  in09::X_INPUT_GAMEPAD pad{};
  const bool native_active = in09::ReadTouchGamepad(user, &pad);
  in09::X_INPUT_GAMEPAD compatibility{};
  const bool compatibility_active =
      in09::TouchControlsAvailable() &&
      in09::mnk::ReadVirtualControllerCompatibilityGamepad(user, compatibility);
  if (!native_active && !compatibility_active) {
    return false;
  }
  if (compatibility_active) {
    pad.buttons = uint16_t(uint16_t(pad.buttons) | uint16_t(compatibility.buttons));
    pad.left_trigger = std::max(pad.left_trigger, compatibility.left_trigger);
    pad.right_trigger = std::max(pad.right_trigger, compatibility.right_trigger);
    const auto axis = [](int16_t a, int16_t b) -> int16_t {
      return std::abs(int(a)) >= std::abs(int(b)) ? a : b;
    };
    pad.thumb_lx = axis(pad.thumb_lx, compatibility.thumb_lx);
    pad.thumb_ly = axis(pad.thumb_ly, compatibility.thumb_ly);
    pad.thumb_rx = axis(pad.thumb_rx, compatibility.thumb_rx);
    pad.thumb_ry = axis(pad.thumb_ry, compatibility.thumb_ry);
  }
  out->buttons = uint16_t(pad.buttons);
  out->left_trigger = pad.left_trigger;
  out->right_trigger = pad.right_trigger;
  out->thumb_lx = int16_t(pad.thumb_lx);
  out->thumb_ly = int16_t(pad.thumb_ly);
  out->thumb_rx = int16_t(pad.thumb_rx);
  out->thumb_ry = int16_t(pad.thumb_ry);
  return true;
}

bool TouchRumbleAvailable(rex::u32 user) noexcept {
  return in09::TouchGamepadRumbleAvailable(user);
}

bool TouchRumble(rex::u32 user, rex::u16 low, rex::u16 high) noexcept {
  return in09::WriteTouchGamepadRumble(user, low, high);
}

}  // namespace

void StartTouchInput(rex::ui::IUISystem& ui, WindowSizeFn window_size) {
  if (g_listener) {
    return;
  }
  g_listener = new TouchListener(ui, window_size);
  g_listener_guard = ui.AddEventListener(*g_listener);
  in09::SetTouchInputActiveCallback([&ui] { return !ui.IsExclusiveInputActive(); });
  const uint64_t now = in09::PointerMonotonicNanoseconds();
  in09::GetAbsolutePointerService().SetFocused(ui.IsFocused(), now);
  g_listener->RefreshPresentation(now);
  rex::hid::VirtualPad pad;
  pad.read = &ReadTouchPad;
  pad.rumble_available = &TouchRumbleAvailable;
  pad.rumble = &TouchRumble;
  rex::hid::SetVirtualPad(pad);
}

void StopTouchInput() {
  if (!g_listener) {
    return;
  }
  rex::hid::SetVirtualPad({});
  in09::WriteTouchGamepadRumble(0, 0, 0);
  in09::SetTouchInputActiveCallback({});
  g_listener_guard = {};
  in09::GetAbsolutePointerService().CancelAll(in09::PointerMonotonicNanoseconds());
  delete g_listener;
  g_listener = nullptr;
}

}  // namespace liberty
