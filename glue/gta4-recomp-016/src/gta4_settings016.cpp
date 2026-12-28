/**
 * @file        gta4_settings016.cpp
 * @brief       Liberty4Ever: the game's settings owner
 */
#include "gta4_settings016.h"

namespace liberty {

Gta4Settings& Gta4Settings::Get() {
  static Gta4Settings settings;
  return settings;
}

}  // namespace liberty
