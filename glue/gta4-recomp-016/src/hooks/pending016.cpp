/**
 * @file        pending016.cpp
 * @brief       Liberty4Ever: temporary stand-ins for game code not yet moved to ReXGlue 0.16
 *
 * The hooks ported so far call into areas that move later in phase 5
 * (docs/REXGLUE_UPGRADE.md):
 *   - the touch controls (input/context_touch_*.cpp, gta4_touch_*.cpp): help
 *     text tracking, the weapon HUD sprite, the radar viewport, the gameplay
 *     transition, the layout editor and frontend touch capture;
 *   - quick save (gta4_quicksave_hooks.cpp): its menu text;
 *   - the 64-player multiplayer layer (gta4_multiplayer_64_hooks.cpp): the
 *     primary player info alias;
 *   - Sony controller features (not used on Android).
 * Until those files are ported these do what the game does without them: no
 * touch help, the original drawing and function run once, the radar not
 * redirected, no editor, the game's own quick save text. Each is deleted when its file is ported (the link then fails if
 * one is left behind, since the real definition would be duplicated).
 */
#include <cstdint>

#include "gta4_init.h"
#include "gta4_quicksave_hooks.h"
#include "input/context_touch_context.h"
#include "input/context_touch_controls.h"
#include "input/context_touch_radar.h"

// Run the original once, as without the touch and multiplayer layers.
void GTA4_RunWithPrimaryPlayerInfoAlias(PPCContext& ctx, uint8_t* base,
                                        void (*original)(PPCContext&, uint8_t*)) {
  original(ctx, base);
}

void GTA4_TouchCaptureFrontendDraw(PPCContext& ctx, uint8_t* base,
                                   void (*original)(PPCContext&, uint8_t*)) {
  original(ctx, base);
}

namespace gta4::quicksave {
bool ResolveText(PPCContext& context, uint8_t* base) {
  (void)context;
  (void)base;
  return false;  // the game's own text
}
}  // namespace gta4::quicksave

namespace rex09::input::sony {
bool SetFeaturesEnabled(bool enabled) {
  (void)enabled;
  return false;
}
}  // namespace rex09::input::sony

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

void RequestContextTouchEditor() noexcept {}

bool ContextTouchEditorCapturesInput(uint64_t monotonic_ns) noexcept {
  (void)monotonic_ns;
  return false;
}

ContextTouchGameplayTransition::ContextTouchGameplayTransition() noexcept = default;
ContextTouchGameplayTransition::~ContextTouchGameplayTransition() = default;

}  // namespace gta4::input
