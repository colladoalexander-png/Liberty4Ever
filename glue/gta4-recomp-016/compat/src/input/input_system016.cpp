/**
 * @file        input/input_system016.cpp
 * @brief       Liberty4Ever: the 0.9 input system facade on ReXGlue 0.16 (rex09/input/input_system.h)
 */
#include <rex09/input/input_system.h>

#include <rex/hid/virtual_pad.h>

namespace rex09::input {

bool InputSystem::TryGetLastState(uint32_t user_index, X_INPUT_STATE* out_state) {
  ::rex::hid::PadState state;
  ::rex::u32 packet = 0;
  if (!out_state || !::rex::hid::TryGetLastPadReading(user_index, &state, &packet)) {
    return false;
  }
  *out_state = {};
  out_state->packet_number = packet;
  out_state->gamepad.buttons = state.buttons;
  out_state->gamepad.left_trigger = state.left_trigger;
  out_state->gamepad.right_trigger = state.right_trigger;
  out_state->gamepad.thumb_lx = state.thumb_lx;
  out_state->gamepad.thumb_ly = state.thumb_ly;
  out_state->gamepad.thumb_rx = state.thumb_rx;
  out_state->gamepad.thumb_ry = state.thumb_ry;
  return true;
}

InputSystem* GetInputSystem() {
  static InputSystem system;
  return &system;
}

}  // namespace rex09::input
