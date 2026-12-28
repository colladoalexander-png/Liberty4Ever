/**
 * @file        rex09/input/mnk/mnk_input_driver.h
 * @brief       Liberty4Ever: the 0.9 keyboard/mouse sampling point, on ReXGlue 0.16
 *
 * On 0.9 the keyboard and mouse driver kept per-key presses and relative mouse
 * motion for the game's native gameplay input. 0.16 maps the keyboard and
 * mouse onto the pad itself, so this sampling point reports nothing: the game
 * sees keyboard and mouse through the pad, and touch and controllers as before.
 */
#pragma once

#include <array>
#include <cstdint>

#include <rex09/input/mnk/controller_compatibility.h>
#include <rex09/input/mnk/pointer_motion.h>
#include <rex09/ui/ui_event.h>

namespace rex09::input::mnk {

struct NativeInputState {
  std::array<uint8_t, 256> keys{};
  std::array<uint8_t, 256> pressed_keys{};
  uint32_t user_index = 0;
  double mouse_dx = 0.0;
  double mouse_dy = 0.0;
  int32_t mouse_wheel = 0;
  double mouse_sensitivity = 1.0;
  rex09::ui::MouseEvent::MotionSource mouse_source = rex09::ui::MouseEvent::MotionSource::kGeneric;
  bool mouse_has_motion = false;
  uint64_t mouse_reset_generation = 0;
  bool invert_mouse_y = false;
  uint64_t last_key_event_sequence = 0;
  uint64_t key_state_generation = 0;
  std::array<uint64_t, 256> key_event_sequences{};
};

/** 0.16: always false (no separate keyboard/mouse interval). */
inline bool ConsumeNativeInputState(NativeInputState* out_state) {
  (void)out_state;
  return false;
}

}  // namespace rex09::input::mnk
