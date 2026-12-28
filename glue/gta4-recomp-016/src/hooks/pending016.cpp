/**
 * @file        pending016.cpp
 * @brief       Liberty4Ever: temporary stand-ins for game code not yet moved to ReXGlue 0.16
 *
 * The hooks ported so far call into areas that move later in phase 5
 * (docs/REXGLUE_UPGRADE.md):
 *   - quick save (gta4_quicksave_hooks.cpp): its menu text and the launcher's cheats;
 *   - the 64-player multiplayer layer (gta4_multiplayer_64_hooks.cpp): the
 *     primary player info alias. Multiplayer is skipped for the first 0.16
 *     build, so this one stays until it comes back;
 *   - Sony controller features (not used on Android).
 * Until those files are ported these do what the game does without them: the
 * original function runs once, the game's own quick save text. Each is deleted
 * when its file is ported (the link then fails if one is left behind, since
 * the real definition would be duplicated). The touch stand-ins went away
 * with the touch controls.
 */
#include <cstdint>

#include "gta4_init.h"
#include "gta4_quicksave_hooks.h"

// Run the original once, as without the multiplayer layer.
void GTA4_RunWithPrimaryPlayerInfoAlias(PPCContext& ctx, uint8_t* base,
                                        void (*original)(PPCContext&, uint8_t*)) {
  original(ctx, base);
}

namespace gta4::quicksave {
bool ResolveText(PPCContext& context, uint8_t* base) {
  (void)context;
  (void)base;
  return false;  // the game's own text
}
// The native-function registrations the game makes (achievement award, ...):
// quick save watches them; until it moves the game keeps its own handlers.
void ObserveNativeRegistration(PPCContext& context, uint8_t* base) {
  (void)context;
  (void)base;
}
// The launcher's cheat menu (android_platform_stubs.cpp): not queued until quick save moves.
bool QueueCheat(uint32_t index) {
  (void)index;
  return false;
}
}  // namespace gta4::quicksave

// Sony controller gestures (gta4_sony_feedback.cpp, not used on Android): no
// replay, nothing to close at the end of a poll.
void GTA4_SonyEndPoll(PPCContext& context, uint8_t* base) {
  (void)context;
  (void)base;
}
void GTA4_SonyReplay(PPCContext& context, uint8_t* base, uint32_t control) {
  (void)context;
  (void)base;
  (void)control;
}

namespace rex09::input::sony {
bool SetFeaturesEnabled(bool enabled) {
  (void)enabled;
  return false;
}
}  // namespace rex09::input::sony
