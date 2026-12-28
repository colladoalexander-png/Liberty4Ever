/**
 * @file        touch_input016.h
 * @brief       Liberty4Ever: the touch controls' input on ReXGlue 0.16 (touch_input016.cpp)
 */
#pragma once

#include <cstdint>

namespace rex::ui {
class IUISystem;
}

namespace liberty {

/** The window size in pixels; false when it is not known yet. */
using WindowSizeFn = bool (*)(uint32_t& width, uint32_t& height);

/** Feeds the touch controls from 0.16's UI events and merges their pad into the title's. */
void StartTouchInput(rex::ui::IUISystem& ui, WindowSizeFn window_size);
void StopTouchInput();

}  // namespace liberty
