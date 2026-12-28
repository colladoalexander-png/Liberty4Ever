/**
 * @file        virtual_pad.h
 * @brief       Liberty4Ever: an on-screen pad merged into a user's pad
 *
 * The port's touch controls drive the game as a controller. On 0.9 the input
 * system merged them into the pad the title reads (buttons ORed, the larger
 * trigger, the stick pushed further), after the real controllers, and sent
 * vibration to the phone when no controller took it. These hooks keep that
 * on 0.16: the reader is merged into the user's pad after the deadzones and
 * the controller tuning (the touch controls apply their own), and its presses
 * count like any pad's.
 */
#pragma once

#include <rex/hid/pad.h>
#include <rex/platform.h>
#include <rex/types.h>

namespace rex::hid {

struct VirtualPad {
  /** Fills the state and returns true while the on-screen pad is active for the user. */
  bool (*read)(u32 user, PadState* state) noexcept = nullptr;
  /** True when vibration can be shown (the phone's vibrator), reported as pad motors. */
  bool (*rumble_available)(u32 user) noexcept = nullptr;
  /** Shows vibration when no controller took it; returns true when it did. */
  bool (*rumble)(u32 user, u16 low, u16 high) noexcept = nullptr;
};

/** Sets or clears (all null) the on-screen pad. Any thread. */
REX_HID_API void SetVirtualPad(const VirtualPad& pad) noexcept;

/**
 * The last pad state the title read for the user (0.9's InputSystem::TryGetLastState),
 * with its packet number; false before the first successful read. Any thread.
 */
REX_HID_API bool TryGetLastPadReading(u32 user, PadState* state, u32* packet) noexcept;

}  // namespace rex::hid
