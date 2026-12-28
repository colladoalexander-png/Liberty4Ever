/**
 * @file        kernel/kernel_settings.h
 *
 * @copyright   Copyright (c) 2026 Tom Clay <tomc@tctechstuff.com>
 *              All rights reserved.
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#pragma once

#include <string>

#include <filesystem>

#include <rex/platform.h>
#include <rex/setting.h>
#include <rex/types.h>

namespace rex::kernel {

class REX_KERNEL_API KernelSettings final : public SettingOwner {
 public:
  REX_SETTING(bool, headless, false, "System dialogs return immediately without showing");
  REX_SETTING(u32, user_language, 1, "XLanguage ID. When 0, the title reads the host language",
              kLockedInGame);
  REX_SETTING(u32, user_country, 103, "Console country code", kLockedInGame);
  REX_SETTING(u32, license_mask, 0, "Content license mask", kLockedInGame);
  // Liberty4Ever: the 0.9 port kept marketplace packages (the episodes) in one
  // flat folder, <install>/dlc/<package>. Empty keeps 0.16's per-profile layout.
  REX_SETTING(std::filesystem::path, marketplace_root, "",
              "Folder that holds the marketplace packages directly; empty uses the content root",
              kLockedInGame);
  REX_SETTING(std::string, command_line, "", "Arguments the title sees after default.xex",
              kLockedInGame);
  REX_SETTING(std::string, debug_text_encoding, "utf8",
              "Encoding of narrow debug text of the title", Allowed("utf8", "shift_jis"));

  KernelSettings();
};

}  // namespace rex::kernel
