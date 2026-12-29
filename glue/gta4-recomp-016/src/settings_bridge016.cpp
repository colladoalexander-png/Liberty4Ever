/**
 * @file        settings_bridge016.cpp
 * @brief       Liberty4Ever: native.toml and the launcher's 0.9 setting names on ReXGlue 0.16
 *
 * The launcher and the in-game menus read and write native.toml with the 0.9
 * names (audio_maxqframes, gamepad_left_sensitivity, ...), and the renderer
 * and the game hooks keep their own options in the 0.9 settings registry
 * (liberty-runtime09). This file:
 *   - loads native.toml from the app folder, the folder the 0.9 app used
 *     (<external files>/LibertyRecomp on Android);
 *   - defines the 0.9 names whose behaviour now belongs to 0.16 systems, so
 *     they load, save and change exactly as before;
 *   - forwards those values to the 0.16 settings (docs/REXGLUE_UPGRADE.md,
 *     "Phase 4 area by area"): at start at the file layer, when the value is
 *     not the default; on a later change at the runtime layer.
 */
#include <rex09/platform.h>  // REX_PLATFORM_ANDROID
#include "settings_bridge016.h"

#include <algorithm>
#include <array>
#include <span>
#include <vector>
#include <string>

#include <rex/app/app.h>
#include <string_view>

#include <rex/logging/log_category.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>

#include <rex09/cvar.h>

// The 0.9 names, with their 0.9 defaults and descriptions.
REXCVAR_DEFINE_INT32(audio_maxqframes, REX_PLATFORM_ANDROID ? 32 : 64, "Audio",
                     "Maximum buffered guest audio blocks (range 4-64)")
    .range(4, 64)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(audio_adaptive_buffer, true, "Audio",
                    "Rebuild a short audio queue after dropouts");
REXCVAR_DEFINE_BOOL(audio_low_latency, false, "Audio",
                    "Android: open AAudio in low-latency (MMAP) mode")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(audio_mute, false, "Audio", "Mute audio output");
REXCVAR_DEFINE_BOOL(guide_button, false, "Input", "Enable guide button pass-through");
REXCVAR_DEFINE_DOUBLE(gamepad_left_deadzone, 0.0, "Input/Controller", "Left stick radial deadzone")
    .range(0, .4);
REXCVAR_DEFINE_DOUBLE(gamepad_right_deadzone, 0.0, "Input/Controller",
                      "Right stick radial deadzone")
    .range(0, .4);
REXCVAR_DEFINE_DOUBLE(gamepad_left_sensitivity, 1.0, "Input/Controller", "Left stick sensitivity")
    .range(.25, 2);
REXCVAR_DEFINE_DOUBLE(gamepad_right_sensitivity, 1.0, "Input/Controller",
                      "Right stick sensitivity")
    .range(.25, 2);
REXCVAR_DEFINE_DOUBLE(gamepad_response_curve, 1.0, "Input/Controller", "Stick response exponent")
    .range(.5, 2);
REXCVAR_DEFINE_DOUBLE(gamepad_trigger_threshold, 0.0, "Input/Controller", "Trigger deadzone")
    .range(0, .4);
REXCVAR_DEFINE_BOOL(gamepad_invert_left_x, false, "Input/Controller",
                    "Invert left stick horizontally");
REXCVAR_DEFINE_BOOL(gamepad_invert_left_y, false, "Input/Controller",
                    "Invert left stick vertically");
REXCVAR_DEFINE_BOOL(gamepad_invert_right_x, false, "Input/Controller",
                    "Invert right stick horizontally");
REXCVAR_DEFINE_BOOL(gamepad_invert_right_y, false, "Input/Controller",
                    "Invert right stick vertically");
REXCVAR_DEFINE_DOUBLE(gamepad_rumble_strength, 1.0, "Input/Controller",
                      "Physical controller rumble multiplier")
    .range(0, 1);

// The 0.9 runtime's folder options; the launcher passes --game_data_root.
REXCVAR_DEFINE_STRING(game_data_root, "", "Runtime", "Override game data path");
REXCVAR_DEFINE_STRING(user_data_root, "", "Runtime", "Override user data path");
REXCVAR_DEFINE_STRING(update_data_root, "", "Runtime", "Override update data path");
REXCVAR_DEFINE_STRING(cache_root, "", "Runtime", "Override shader cache path");
REXCVAR_DEFINE_STRING(saved_game_root, "", "Runtime", "Override loose saved-game path");
REXCVAR_DEFINE_BOOL(data_file_mods, false, "Runtime",
                    "Enable read-only compatible loose data overlays")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

namespace liberty {
namespace {

struct LegacyName {
  std::string_view legacy;   // 0.9 name in native.toml
  std::string_view current;  // 0.16 setting
};

constexpr std::array<LegacyName, 16> kLegacyNames = {{
    {"audio_maxqframes", "apu.max_queued_frames"},
    {"audio_adaptive_buffer", "apu.adaptive_buffer"},
    {"audio_low_latency", "apu.android_low_latency"},
    {"audio_mute", "apu.mute"},
    {"guide_button", "hid.guide_button"},
    {"gamepad_left_deadzone", "hid.left_stick_deadzone"},
    {"gamepad_right_deadzone", "hid.right_stick_deadzone"},
    {"gamepad_left_sensitivity", "hid.left_stick_sensitivity"},
    {"gamepad_right_sensitivity", "hid.right_stick_sensitivity"},
    {"gamepad_response_curve", "hid.stick_response_curve"},
    {"gamepad_trigger_threshold", "hid.trigger_threshold"},
    {"gamepad_invert_left_x", "hid.invert_left_x"},
    {"gamepad_invert_left_y", "hid.invert_left_y"},
    {"gamepad_invert_right_x", "hid.invert_right_x"},
    {"gamepad_invert_right_y", "hid.invert_right_y"},
    {"gamepad_rumble_strength", "hid.rumble_strength"},
}};

void Forward(rex::SettingsRegistry& settings, const LegacyName& name, rex::SettingLayer layer) {
  auto setting = settings.Find(name.current);
  if (!setting) {
    REXLOG_WARN("settings bridge: {} has no 0.16 setting {}", name.legacy, name.current);
    return;
  }
  const std::string value = rex09::cvar::GetFlagByName(name.legacy);
  if (auto set = (*setting)->SetText(layer, value); !set) {
    REXLOG_WARN("settings bridge: {} = {} not taken by {}: {}", name.legacy, value, name.current,
                set.error().GetDescription());
  }
}

void SetPath(rex::SettingsRegistry& settings, std::string_view key,
             const std::filesystem::path& value) {
  auto setting = settings.Find(key);
  if (!setting) {
    REXLOG_WARN("settings bridge: no 0.16 setting {}", key);
    return;
  }
  if (auto set = (*setting)->SetText(rex::SettingLayer::kTitle, value.string()); !set) {
    REXLOG_WARN("settings bridge: {} = {} not taken: {}", key, value.string(),
                set.error().GetDescription());
  }
}

// The folders of the 0.9 app (gta4-recomp/src/gta4_app.h, OnConfigurePaths),
// all under the app folder (LibertyRecomp), set at the title layer so a
// The resolved 0.9 folders (GameRoot/CacheRoot).
std::filesystem::path g_game_root;
std::filesystem::path g_cache_root;

// config file or command line can still move them.
void ApplyLegacyPaths(const std::filesystem::path& app_root, rex::SettingsRegistry& settings) {
  const auto value = [](const char* name) {
    return std::filesystem::path(rex09::cvar::GetFlagByName(name));
  };
  std::filesystem::path game = value("game_data_root");
  if (game.empty()) {
    game = app_root / "game";
  }
  SetPath(settings, "title.game_root", game);

  std::filesystem::path update = value("update_data_root");
  std::error_code error;
  if (update.empty() && std::filesystem::is_directory(game / "update", error)) {
    update = game / "update";
  }
  if (!update.empty()) {
    SetPath(settings, "title.update_root", update);
  }

  // Saves, profile and content: <root>/saves (0.9 user_data_root and
  // saved_game_root were both this folder).
  const std::filesystem::path user = value("user_data_root");
  SetPath(settings, "app.user_root", user.empty() ? app_root / "saves" : user);

  // The episodes: <install>/dlc/<package>, beside "game" (0.9's marketplace
  // content root; the launcher installs them there).
  SetPath(settings, "kernel.marketplace_root", game.parent_path() / "dlc");

  const std::filesystem::path cache = value("cache_root");
  SetPath(settings, "app.cache_root", cache.empty() ? app_root / "shader_cache" : cache);
  g_game_root = game;
  g_cache_root = cache.empty() ? app_root / "shader_cache" : cache;

  REXLOG_INFO("settings bridge: game {}, update {}, saves {}, episodes {}", game.string(),
              update.empty() ? std::string("none") : update.string(),
              (user.empty() ? app_root / "saves" : user).string(),
              (game.parent_path() / "dlc").string());
}

void ApplyLaunchArguments(std::span<const std::string> args) {
  // The launcher passes the 0.9 names as --name=value. They take the place of
  // native.toml for this launch (0.9 command-line values), so they are read
  // before the file. 0.16 options (--scope.name) pass through unread.
  std::vector<std::string> storage;
  storage.reserve(args.size() + 1);
  storage.emplace_back("liberty4ever");
  for (const std::string& arg : args) {
    storage.push_back(arg);
  }
  std::vector<char*> argv;
  argv.reserve(storage.size());
  for (std::string& arg : storage) {
    argv.push_back(arg.data());
  }
  rex09::cvar::Init(static_cast<int>(argv.size()), argv.data());
}

}  // namespace

rex::Result<void> LoadNativeConfig(const std::filesystem::path& app_root,
                                   std::span<const std::string> args,
                                   rex::SettingsRegistry& settings) {
  ApplyLaunchArguments(args);
  // The launcher's --name=value options are the 0.9 settings read above. Keep
  // 0.16's own command-line parser from reporting each one as unknown. The
  // 0.9 SDK's diagnostics and log-rotation options have no 0.16 setting.
  rex::app::SetForeignOptionFilter([](std::string_view name) {
    static constexpr std::array<std::string_view, 4> kRetired = {
        "diagnostics", "diagnostics_categories", "log_max_file_size_mb", "log_max_files"};
    return rex09::cvar::GetFlagInfo(name) != nullptr ||
           std::ranges::find(kRetired, name) != kRetired.end();
  });
  const std::filesystem::path path = app_root / "native.toml";
  const auto loaded = rex09::cvar::LoadConfigWithResult(path);
  switch (loaded.status) {
    case rex09::cvar::ConfigLoadStatus::kLoaded:
      REXLOG_INFO("settings bridge: loaded {}", path.string());
      break;
    case rex09::cvar::ConfigLoadStatus::kNotFound:
      REXLOG_INFO("settings bridge: no {} yet, defaults apply", path.string());
      break;
    case rex09::cvar::ConfigLoadStatus::kError:
      // As on 0.9: the file stays unchanged, the defaults apply.
      REXLOG_ERROR("settings bridge: {}:{}:{}: {} (file left unchanged)", path.string(),
                   loaded.line, loaded.column, loaded.error);
      break;
  }
  ApplyLegacyPaths(app_root, settings);
  for (const LegacyName& name : kLegacyNames) {
    if (rex09::cvar::HasNonDefaultValue(name.legacy)) {
      Forward(settings, name, rex::SettingLayer::kFile);
    }
    // Later changes (launcher, menus) follow at the runtime layer.
    rex09::cvar::RegisterChangeCallback(
        name.legacy, [&settings, name](std::string_view, std::string_view) {
          Forward(settings, name, rex::SettingLayer::kRuntime);
        });
  }
  return {};
}

const std::filesystem::path& GameRoot() {
  return g_game_root;
}

const std::filesystem::path& CacheRoot() {
  return g_cache_root;
}

}  // namespace liberty
