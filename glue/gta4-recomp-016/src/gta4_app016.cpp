/**
 * @file        gta4_app016.cpp
 * @brief       Liberty4Ever: the game as a ReXGlue 0.16 title app
 *
 * First step of phase 5 (docs/REXGLUE_UPGRADE.md): the recompiled code runs
 * as a 0.16 title with the port's renderer as its graphics driver. The game
 * hooks of the 0.9 app (gta4-recomp/src) are ported onto this app area by
 * area in the next steps.
 */
#include <rex/app/title_app.h>
#include <rex/result.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>

#include "gta4_init.h"
#include "gta4_settings016.h"

namespace {

class Gta4App final : public rex::app::TitleApp {
 public:
  Gta4App() : TitleApp("liberty4ever", GetRecompiledModule()) {}

 protected:
  [[nodiscard]] rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    REX_TRY_VOID(settings.Register(liberty::Gta4Settings::Get()));
    // The port's renderer (module rexgpu-xenos-gta4-native) draws the game.
    // At the title layer, so the config file and the command line still win.
    if (auto driver = settings.Find("gpu.driver")) {
      REX_TRY_VOID((*driver)->SetText(rex::SettingLayer::kTitle, "gta4-native"));
    }
    return {};
  }
};

}  // namespace

REX_TITLE_APP(Gta4App)
