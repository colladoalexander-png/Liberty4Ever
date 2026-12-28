/**
 * @file        settings_bridge016.h
 * @brief       Liberty4Ever: native.toml and the launcher's 0.9 setting names on ReXGlue 0.16
 */
#pragma once

#include <filesystem>
#include <span>
#include <string>

#include <rex/result.h>

namespace rex {
class SettingsRegistry;
}  // namespace rex

namespace liberty {

/**
 * Applies the launcher's 0.9 --name=value arguments, loads <app_root>/native.toml
 * into the 0.9 settings registry, sets the 0.16 folders the 0.9 app used
 * (game, update, saves, shader cache), and forwards the 0.9 names that 0.16
 * systems now own to their 0.16 settings, now and on every later change. Call
 * once, from the app's OnConfigure.
 */
[[nodiscard]] rex::Result<void> LoadNativeConfig(const std::filesystem::path& app_root,
                                                 std::span<const std::string> args,
                                                 rex::SettingsRegistry& settings);

/** After LoadNativeConfig: the game folder and the cache folder, as 0.9 resolved them. */
const std::filesystem::path& GameRoot();
const std::filesystem::path& CacheRoot();

}  // namespace liberty
