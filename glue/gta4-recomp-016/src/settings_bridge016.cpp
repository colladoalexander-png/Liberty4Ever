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
#include "settings_bridge016.h"

#include <array>
#include <string>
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

}  // namespace

rex::Result<void> LoadNativeConfig(const std::filesystem::path& app_root,
                                   rex::SettingsRegistry& settings) {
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

}  // namespace liberty
