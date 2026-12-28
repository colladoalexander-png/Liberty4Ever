/**
 * @file        pending016.cpp
 * @brief       Liberty4Ever: temporary stand-ins for game code not yet moved to ReXGlue 0.16
 *
 * The renderer hooks (gta4_native_hooks.cpp) call into two areas that move
 * later in phase 5 (docs/REXGLUE_UPGRADE.md):
 *   - the in-game menu extension (gta4_frontend_hooks.cpp): DrawSliders;
 *   - the touch controls (input/context_touch_*.cpp): help text tracking, the
 *     weapon HUD sprite, the radar viewport and the gameplay transition.
 * Until those files are ported these do what the game does without them: no
 * extra sliders, no touch help, the original sprite drawn once, the radar not
 * redirected. Each is deleted when its file is ported (the link then fails if
 * one is left behind, since the real definition would be duplicated).
 */
#include <cstdint>

#include "gta4_init.h"
#include "gta4_frontend_hooks.h"
#include "input/context_touch_context.h"
#include "input/context_touch_controls.h"
#include "input/context_touch_radar.h"

namespace gta4::frontend_menu {
void DrawSliders(PPCContext& ctx, uint8_t* base) {
  (void)ctx;
  (void)base;
}
}  // namespace gta4::frontend_menu

namespace gta4::input {

void BeginTouchHelpDraw(uint8_t* base, uint32_t help_object) noexcept {
  (void)base;
  (void)help_object;
}

void ObserveTouchHelpText(uint8_t* base, uint32_t text) noexcept {
  (void)base;
  (void)text;
}

void EndTouchHelpText() noexcept {}

void EndTouchHelpDraw() noexcept {}

void DrawTouchWeaponHudSprite(PPCContext& context, uint8_t* base,
                              void (*original)(PPCContext&, uint8_t*)) {
  if (original) {
    original(context, base);
  }
}

bool TouchRadarLocalViewport(uint8_t* base) noexcept {
  (void)base;
  return false;
}

ContextTouchGameplayTransition::ContextTouchGameplayTransition() noexcept = default;
ContextTouchGameplayTransition::~ContextTouchGameplayTransition() = default;

}  // namespace gta4::input
