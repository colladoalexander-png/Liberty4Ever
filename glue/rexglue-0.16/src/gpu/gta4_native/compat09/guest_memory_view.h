/**
 * @file        guest_memory_view.h
 * @brief       Liberty4Ever: the renderer's view of guest memory on ReXGlue 0.16
 *
 * On 0.9 the renderer held the 0.9 memory system and called its
 * TranslateVirtual/TranslatePhysical. On 0.16 the guest memory belongs to the
 * 0.16 kernel, so the same two calls go through bridge016.h, whose translation
 * functions the title sets when it attaches (liberty016::SetGuestTranslation).
 */
#pragma once

#include <cstdint>

#include "bridge016.h"

namespace rex09::memory {

class GuestMemoryView {
 public:
  template <typename T = uint8_t*>
  T TranslateVirtual(uint32_t guest_address) const {
    return reinterpret_cast<T>(liberty016::TranslateVirtual(guest_address));
  }
  template <typename T = uint8_t*>
  T TranslatePhysical(uint32_t guest_address) const {
    return reinterpret_cast<T>(liberty016::TranslatePhysical(guest_address & 0x1FFFFFFF));
  }

  static const GuestMemoryView& Get() {
    static const GuestMemoryView view;
    return view;
  }
};

}  // namespace rex09::memory
