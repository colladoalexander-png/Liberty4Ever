/**
 * @file        bridge016.h
 * @brief       Liberty4Ever: plain functions between the renderer's rex09 code and ReXGlue 0.16
 *
 * The renderer and its copied 0.9 SDK code (namespace rex09) never include
 * 0.16 headers, and 0.16 code never includes rex09 headers. They meet only
 * through these declarations, which use no SDK types.
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace liberty016 {

/** spdlog levels: 0 trace, 1 debug, 2 info, 3 warn, 4 error, 5 critical. */
void Log(int level, const char* category, const char* text, size_t length);

/** Guest memory, set when the driver attaches the title (null before). */
using TranslateFn = uint8_t* (*)(uint32_t guest_address);
void SetGuestTranslation(TranslateFn virtual_fn, TranslateFn physical_fn);
uint8_t* TranslateVirtual(uint32_t guest_address);
uint8_t* TranslatePhysical(uint32_t guest_address);

}  // namespace liberty016
