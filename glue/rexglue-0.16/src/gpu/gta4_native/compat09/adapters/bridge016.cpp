/**
 * @file        adapters/bridge016.cpp
 * @brief       Liberty4Ever: the 0.16 side of bridge016.h (includes only 0.16 headers)
 */
#include "bridge016.h"

#include <atomic>
#include <string_view>

#include <rex/logging/log_category.h>

namespace liberty016 {
namespace {
std::atomic<TranslateFn> g_virtual{nullptr};
std::atomic<TranslateFn> g_physical{nullptr};
}  // namespace

void Log(int level, const char* category, const char* text, size_t length) {
  const std::string_view message(text, length);
  const std::string_view name = category ? category : "gta4-native";
  switch (level) {
    case 0:
    case 1:
      REXGPU_DEBUG("[{}] {}", name, message);
      break;
    case 2:
      REXGPU_INFO("[{}] {}", name, message);
      break;
    case 3:
      REXGPU_WARN("[{}] {}", name, message);
      break;
    default:
      REXGPU_ERROR("[{}] {}", name, message);
      break;
  }
}

void SetGuestTranslation(TranslateFn virtual_fn, TranslateFn physical_fn) {
  g_virtual.store(virtual_fn, std::memory_order_release);
  g_physical.store(physical_fn, std::memory_order_release);
}

uint8_t* TranslateVirtual(uint32_t guest_address) {
  const TranslateFn fn = g_virtual.load(std::memory_order_acquire);
  return fn ? fn(guest_address) : nullptr;
}

uint8_t* TranslatePhysical(uint32_t guest_address) {
  const TranslateFn fn = g_physical.load(std::memory_order_acquire);
  return fn ? fn(guest_address) : nullptr;
}

}  // namespace liberty016
