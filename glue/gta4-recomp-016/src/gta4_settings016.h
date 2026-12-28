/**
 * @file        gta4_settings016.h
 * @brief       Liberty4Ever: the game's own settings on ReXGlue 0.16 (scope "gta4")
 *
 * On 0.9 the game's options were 0.9 cvars (REXCVAR_DEFINE_*), saved in
 * native.toml under the names the launcher writes. Each hook ported to 0.16
 * moves its option here as a 0.16 setting. The launcher's 0.9 names reach
 * them through the settings bridge (docs/REXGLUE_UPGRADE.md, phase 5 step 2):
 * gta4_<name> on 0.9 is gta4.<name> here.
 */
#pragma once

#include <rex/setting.h>

namespace liberty {

class Gta4Settings final : public rex::SettingOwner {
 public:
  Gta4Settings() : SettingOwner("gta4") {}

  REX_SETTING(bool, stale_object_guard, true,
              "Treat an object whose pointers lead to unmapped memory as absent instead of "
              "crashing (sub_8296E480, sub_8296E310, sub_8297CE78, sub_82477E30)");

  /** The app's settings, registered by the app in OnConfigure. */
  static Gta4Settings& Get();
};

}  // namespace liberty
