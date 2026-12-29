/**
 * @file        gta4_app016.cpp
 * @brief       Liberty4Ever: the game as a ReXGlue 0.16 title app
 *
 * First step of phase 5 (docs/REXGLUE_UPGRADE.md): the recompiled code runs
 * as a 0.16 title with the port's renderer as its graphics driver. The game
 * hooks of the 0.9 app (gta4-recomp/src) are ported onto this app area by
 * area in the next steps.
 */
#include <cstdlib>
#include <rex/app/title_app.h>
#include <rex/kernel/guest_memory.h>
#include <rex/kernel/memory_view.h>
#include <rex/kernel/title_runtime.h>
#include <rex/result.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

#if defined(__ANDROID__)
#include <android/native_window.h>
#endif

#include <rex09/cvar.h>
#include <rex09/filesystem.h>
#include <rex09/graphics/gta4_native/anti_aliasing_policy.h>
#include <rex09/runtime.h>

#include "gta4_frontend_hooks.h"
#include "gta4_touch_coordinator.h"
#include "input/context_touch_controls.h"
#include "input/context_touch_overlay.h"
#include "input/context_touch_settings.h"
#include "touch_input016.h"
#include "rpf_button_prompts.h"
#include "gta4_presentation_options.h"

#include "gta4_init.h"
#include "gta4_settings016.h"
#include "renderer_bridge016.h"
#include "settings_bridge016.h"

REXCVAR_DECLARE(std::string, gta4_touch_icon_directory);

namespace {

rex::ui::IUISystem* g_ui = nullptr;

// The window size the 0.9 hooks read from the display window.
bool ReadWindowSizeChecked(uint32_t& width, uint32_t& height);

void ReadWindowSize(uint32_t& width, uint32_t& height) {
  width = 0;
  height = 0;
#if defined(__ANDROID__)
  if (!g_ui) {
    return;
  }
  auto window = g_ui->GetNativeWindow();
  if (window && window->type == rex::NativeWindow::Type::kAndroid && window->window) {
    auto* native = static_cast<ANativeWindow*>(window->window);
    width = static_cast<uint32_t>(ANativeWindow_getWidth(native));
    height = static_cast<uint32_t>(ANativeWindow_getHeight(native));
  }
#endif
}

bool ReadWindowSizeChecked(uint32_t& width, uint32_t& height) {
  ReadWindowSize(width, height);
  return width != 0 && height != 0;
}

}  // namespace

namespace liberty {
void ApplyStartupGraphicsPolicy();                                          // hooks/gta4_startup.cpp
void StartAndroidServices(const std::filesystem::path& live_settings_file);  // hooks/android/android_startup.cpp
void ApplyDataMods(rex::kernel::TitleRuntime& title,
                   const std::filesystem::path& game_root);           // data_mods016.cpp
}  // namespace liberty

namespace {

class Gta4App final : public rex::app::TitleApp {
 public:
  // "LibertyRecomp": 0.16 keeps the app's files in the folder of this name,
  // the folder the 0.9 app used (native.toml, saves, logs).
  Gta4App() : TitleApp("LibertyRecomp", GetRecompiledModule()) {}

 protected:
  [[nodiscard]] rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    REX_TRY_VOID(settings.Register(liberty::Gta4Settings::Get()));
    // The 0.9 app folder: <XDG_DATA_HOME>/LibertyRecomp, which the launcher
    // points at its data folder (native.toml, saves, shader cache, touch
    // layout). 0.16's own folder (root) is <HOME>/.config/LibertyRecomp on
    // Android, where the launcher never looks.
    app_root_ = AppRoot(root.Get());
    // Every launcher option (--name=value): 0.16 keeps them in the command
    // line; GetArgs() has only the positional arguments.
    REX_TRY_VOID(liberty::LoadNativeConfig(app_root_, GetCommandLine().GetAll(), settings));
    liberty::runtime::SetUserDataRoot(app_root_);
    // 0.9 GTA4App::OnPreSetup: safe mode, then the upscaler / frame generation
    // / anti-aliasing / HDR combination, before the renderer starts.
    liberty::ApplyStartupGraphicsPolicy();
    // The port's renderer (module rexgpu-xenos-gta4-native) draws the game.
    // At the title layer, so the config file and the command line still win.
    if (auto driver = settings.Find("gpu.driver")) {
      REX_TRY_VOID((*driver)->SetText(rex::SettingLayer::kTitle, "gta4-native"));
    }
    return {};
  }

  [[nodiscard]] rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    REX_TRY_VOID(TitleApp::OnTitleLaunch(title));
    // Before any guest code runs, so the renderer reads guest memory from the
    // first command on.
    liberty::renderer::AttachGuestMemory(title.GetGuestMemory().GetView().GetVirtualMembase());
    g_ui = &GetUI();
    liberty::runtime::SetWindowSizeSource(&ReadWindowSize);
    // 0.9 GTA4App::OnPostSetup: the controller's button prompts in xbox360.rpf,
    // laid over the game's files before the title starts.
    gta4::button_prompts::PrepareAndMount(title, liberty::GameRoot(), liberty::CacheRoot());
    // 0.9's loose data mods (<install>/mods, data_file_mods), laid over game: and update:.
    liberty::ApplyDataMods(title, liberty::GameRoot());
    liberty::runtime::SetTitleRuntime(&title);
    liberty::runtime::SetTitleRunning(true);
    // 0.9 GTA4App::OnPostSetup (the parts moved so far).
    static bool started = false;
    if (!started) {
      started = true;
#if defined(__ANDROID__)
      liberty::StartAndroidServices(rex09::filesystem::GetUserFolder() / "live_cvars.txt");
#endif
      gta4::presentation::InitializeOptions();
      rex09::graphics::gta4_native::InitializeAntiAliasingController();
      gta4::frontend_menu::SetConfigPath(app_root_ / "native.toml");
    }
    StartTouch(app_root_);
    return {};
  }

  void OnTitleUnload(rex::kernel::TitleRuntime& title) override {
    StopTouch();
    liberty::runtime::SetTitleRunning(false);
    liberty::runtime::SetTitleRuntime(nullptr);
    TitleApp::OnTitleUnload(title);
  }

 private:
  // 0.9 GTA4App::OnPostSetup / OnCreateDialogs: the touch settings file, the
  // touch controls, their overlay (a 0.16 dialog) and their input.
  void StartTouch(const std::filesystem::path& app_root) {
    if (touch_overlay_) {
      return;
    }
    gta4::input::ConfigureContextTouchSettings(app_root / "touch-controls.ini");
    gta4::input::InitializeContextTouchControls();
    const std::string& icons = REXCVAR_GET(gta4_touch_icon_directory);
    touch_overlay_ = std::make_unique<gta4::input::ContextTouchOverlay>(
        nullptr, icons.empty() ? app_root / "touch-icons" : std::filesystem::path(icons));
    touch_overlay_guard_ = GetUI().AddDialog(*touch_overlay_);
    liberty::StartTouchInput(GetUI(), &ReadWindowSizeChecked);
  }

  void StopTouch() {
    if (!touch_overlay_) {
      return;
    }
    liberty::StopTouchInput();
    (void)gta4::input::FlushContextTouchSettings();
    gta4::input::ShutdownContextTouchControls();
    GTA4_SetTouchTitleInputOwned(false);
    touch_overlay_guard_ = {};
    touch_overlay_.reset();
  }

  static std::filesystem::path AppRoot(const std::filesystem::path& sdk_root) {
    if (const char* data = std::getenv("XDG_DATA_HOME"); data && *data) {
      return std::filesystem::path(data) / "LibertyRecomp";
    }
    return sdk_root;
  }

  std::filesystem::path app_root_;
  std::unique_ptr<gta4::input::ContextTouchOverlay> touch_overlay_;
  rex::ScopeGuard touch_overlay_guard_;
};

}  // namespace

REX_TITLE_APP(Gta4App)
