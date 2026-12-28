/**
 * @file        rex09/input/input_system.h
 * @brief       Liberty4Ever: the parts of the 0.9 input system the game reads, on ReXGlue 0.16
 *
 * The game hooks asked the 0.9 input system for the last pad state the title
 * read (to replay actions the same frame) and for controller motion sensors.
 * On 0.16 the pad state comes from 0.16's input system
 * (rex::hid::TryGetLastPadReading, rex/hid/virtual_pad.h). 0.16 reads no
 * controller motion sensors, so motion is reported as unavailable and the
 * tilt features stay off; the phone's own gyro reaches the game through the
 * launcher (android_platform_stubs.cpp) as before.
 */
#pragma once

#include <cstdint>

#include <rex09/input/input.h>
#include <rex09/input/motion.h>

namespace rex09::input {

class InputSystem {
 public:
  bool TryGetLastState(uint32_t user_index, X_INPUT_STATE* out_state);
  bool TryGetMotionState(uint32_t user_index, MotionState* out_state) {
    (void)user_index;
    if (out_state) {
      *out_state = {};
    }
    return false;
  }
};

/** The process's input system facade (Runtime::input_system()). */
InputSystem* GetInputSystem();

}  // namespace rex09::input
