/**
 * @file        achievements016.cpp
 * @brief       Liberty4Ever: the achievement calls of the runtime facade, on 0.16's XAM
 *
 * Kept apart from runtime016.cpp: 0.16's XAM headers and the port's 0.9
 * kernel headers define the same status macros.
 */
#include <cstdint>

#include <rex/kernel/title_runtime.h>
#include <rex/xam/achievement_manager.h>

namespace liberty::xam016 {

bool HasAchievement(::rex::kernel::TitleRuntime& title, uint32_t id) {
  for (const auto& achievement : title.GetAchievementManager().ListAchievements()) {
    if (achievement.id == id) {
      return true;
    }
  }
  return false;
}

void UnlockAchievement(::rex::kernel::TitleRuntime& title, uint32_t id) {
  (void)title.GetAchievementManager().UnlockAchievement(id,
                                                        ::rex::xam::AchievementNotification::kShow);
}

}  // namespace liberty::xam016
