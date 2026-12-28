/**
 * @file        gta4_display_controllers.cpp
 * @brief       Liberty4Ever: the game's anti-aliasing and HDR controllers, on ReXGlue 0.16
 *
 * Moved unchanged (renamed rex09) out of the 0.9 app (gta4-recomp/src/gta4_app.cpp,
 * the namespace blocks after the settings): the in-game display menu and the
 * renderer hooks read the configured and active anti-aliasing and HDR modes
 * through these functions.
 */
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

#include <rex09/cvar.h>
#include <rex09/graphics/gta4_native/anti_aliasing_policy.h>
#include <rex09/graphics/gta4_native/hdr_policy.h>
#include <rex09/graphics/gta4_native/supersampling_policy.h>
#include <rex09/graphics/gta4_native/title_commands.h>
#include <rex09/graphics/video_mode_util.h>
#include <rex09/logging.h>
#include <rex09/runtime.h>

REXCVAR_DECLARE(std::string, gta4_native_anti_aliasing);
REXCVAR_DECLARE(bool, gta4_native_anti_aliasing_unified);
REXCVAR_DECLARE(std::string, gta4_native_hdr_mode);
REXCVAR_DECLARE(bool, gta4_native_hdr_mode_unified);

namespace {

std::mutex g_anti_aliasing_controller_mutex;
std::atomic<bool> g_anti_aliasing_controller_initialized{false};
std::atomic<rex09::graphics::gta4_native::AntiAliasingMode>
    g_configured_anti_aliasing_mode{rex09::graphics::gta4_native::AntiAliasingMode::kSmaa};
std::atomic<rex09::graphics::gta4_native::AntiAliasingMode>
    g_active_anti_aliasing_mode{rex09::graphics::gta4_native::AntiAliasingMode::kSmaa};
std::mutex g_hdr_controller_mutex;
std::atomic<bool> g_hdr_controller_initialized{false};
std::atomic<rex09::graphics::gta4_native::HdrMode> g_configured_hdr_mode{
    rex09::graphics::gta4_native::HdrMode::kOff};

const char* AntiAliasingCompatibilityName(
    rex09::graphics::gta4_native::AntiAliasingCompatibility compatibility) {
  using Compatibility = rex09::graphics::gta4_native::AntiAliasingCompatibility;
  switch (compatibility) {
    case Compatibility::kCanonical:
      return "canonical";
    case Compatibility::kSpatialAlias:
      return "spatial-alias";
    case Compatibility::kLegacySceneMsaa:
      return "legacy-scene-msaa";
    case Compatibility::kLegacySpatialToggle:
      return "legacy-spatial-toggle";
    case Compatibility::kFallbackOff:
      return "fallback-off";
  }
  return "fallback-off";
}

void InitializeFrontendAntiAliasingControllerLocked() {
  using namespace rex09::graphics::gta4_native;
  if (g_anti_aliasing_controller_initialized.load(std::memory_order_acquire)) {
    return;
  }
  const std::string configured = REXCVAR_GET(gta4_native_anti_aliasing);
  const std::string legacy_scene_msaa = rex09::cvar::GetFlagByName("gta4_native_msaa");
  const auto resolved = ResolveAntiAliasingConfiguration(
      configured, legacy_scene_msaa,
      rex09::cvar::Query<bool>("gta4_native_spatial_aa"),
      REXCVAR_GET(gta4_native_anti_aliasing_unified));
  g_configured_anti_aliasing_mode.store(resolved.mode, std::memory_order_release);
  g_active_anti_aliasing_mode.store(resolved.mode, std::memory_order_release);
  g_anti_aliasing_controller_initialized.store(true, std::memory_order_release);
  const auto route = GetAntiAliasingRoute(resolved.mode);
  REX09LOG_INFO(
      "GTA4AAPolicy owner=frontend event=initialize configured-raw={} legacy-msaa={} "
      "legacy-spatial={} unified={} configured={} active={} compatibility={} "
      "ignored-legacy-msaa={} route-fxaa={} route-smaa={} scene-samples={} ssaa-factor={}",
      configured, legacy_scene_msaa, rex09::cvar::Query<bool>("gta4_native_spatial_aa"),
      REXCVAR_GET(gta4_native_anti_aliasing_unified), AntiAliasingModeName(resolved.mode),
      AntiAliasingModeName(resolved.mode), AntiAliasingCompatibilityName(resolved.compatibility),
      resolved.ignored_legacy_scene_msaa, route.presentation_fxaa, route.presentation_smaa,
      route.scene_sample_count, route.supersampling_pixel_factor);
}

const char* HdrCompatibilityName(
    rex09::graphics::gta4_native::HdrCompatibility compatibility) {
  using Compatibility = rex09::graphics::gta4_native::HdrCompatibility;
  switch (compatibility) {
    case Compatibility::kCanonical:
      return "canonical";
    case Compatibility::kLegacyVulkanHdr:
      return "legacy-vulkan-hdr";
    case Compatibility::kFallbackOff:
      return "fallback-off";
  }
  return "fallback-off";
}

void InitializeFrontendHdrControllerLocked() {
  using namespace rex09::graphics::gta4_native;
  if (g_hdr_controller_initialized.load(std::memory_order_acquire)) {
    return;
  }
  const std::string configured = REXCVAR_GET(gta4_native_hdr_mode);
  const bool legacy_vulkan_hdr = rex09::cvar::Query<bool>("vulkan_hdr");
  const auto resolved = ResolveHdrConfiguration(
      configured, legacy_vulkan_hdr, REXCVAR_GET(gta4_native_hdr_mode_unified));
  const std::string_view resolved_name = HdrModeName(resolved.mode);
  const bool transport_enabled = HdrModeNeedsExtendedOutput(resolved.mode);
  const bool canonical_written =
      rex09::cvar::SetFlagByName("gta4_native_hdr_mode", resolved_name);
  const bool marker_written =
      rex09::cvar::SetFlagByName("gta4_native_hdr_mode_unified", "true");
  const bool transport_written = rex09::cvar::SetFlagByName(
      "vulkan_hdr", transport_enabled ? "true" : "false");
  if (!canonical_written || !marker_written || !transport_written) {
    REX09LOG_ERROR(
        "GTA4HDRPolicy event=initialize-failed configured-raw={} legacy-vulkan-hdr={} "
        "resolved={} canonical-written={} marker-written={} transport-written={}",
        configured, legacy_vulkan_hdr, resolved_name, canonical_written, marker_written,
        transport_written);
  }
  g_configured_hdr_mode.store(resolved.mode, std::memory_order_release);
  g_hdr_controller_initialized.store(true, std::memory_order_release);
  REX09LOG_INFO(
      "GTA4HDRPolicy event=initialize configured-raw={} legacy-vulkan-hdr={} unified={} "
      "configured={} compatibility={} transport={}",
      configured, legacy_vulkan_hdr, REXCVAR_GET(gta4_native_hdr_mode_unified), resolved_name,
      HdrCompatibilityName(resolved.compatibility), transport_enabled);
}

bool ValidateSupersamplingSelection(
    rex09::graphics::gta4_native::AntiAliasingMode mode) {
  using namespace rex09::graphics::gta4_native;
  const uint32_t pixel_factor = GetAntiAliasingRoute(mode).supersampling_pixel_factor;
  if (pixel_factor == 1u) {
    return true;
  }

  auto* runtime = rex09::Runtime::instance();
  auto* graphics = runtime ? runtime->graphics_system() : nullptr;
  auto* window = runtime ? runtime->display_window() : nullptr;
  if (!graphics || graphics->GetTitleCommandAbi(kTitleId) != kTitleCommandAbi || !window) {
    REX09LOG_ERROR(
        "GTA4SSAA event=reject-selection factor={} reason=device-capabilities-unavailable",
        pixel_factor);
    return false;
  }

  uint32_t output_width = window->GetActualPhysicalWidth();
  uint32_t output_height = window->GetActualPhysicalHeight();
  int32_t preset_width = 0;
  int32_t preset_height = 0;
  if (rex09::graphics::video_mode_util::TryGetResolutionPresetFromCVar(preset_width,
                                                                     preset_height) &&
      preset_width > 0 && preset_height > 0) {
    output_width = uint32_t(preset_width);
    output_height = uint32_t(preset_height);
  }

  QueryDeviceCapabilitiesCommand command{};
  DeviceCapabilitiesResult capabilities{};
  if (!output_width || !output_height ||
      !graphics->ExecuteTitleCommand(kTitleId, kTitleCommandAbi, &command, sizeof(command),
                                     &capabilities, sizeof(capabilities))) {
    REX09LOG_ERROR(
        "GTA4SSAA event=reject-selection factor={} output={}x{} "
        "reason=device-query-failed",
        pixel_factor, output_width, output_height);
    return false;
  }

  const auto physical = CalculateSupersampledExtent(
      output_width, output_height, pixel_factor, capabilities.max_image_dimension_2d);
  if (!physical) {
    REX09LOG_ERROR(
        "GTA4SSAA event=reject-selection factor={} output={}x{} max-dimension={} "
        "reason=physical-extent-unsupported",
        pixel_factor, output_width, output_height, capabilities.max_image_dimension_2d);
    return false;
  }
  REX09LOG_INFO(
      "GTA4SSAA event=validate-selection factor={} logical={}x{} physical={}x{} "
      "max-dimension={}",
      pixel_factor, output_width, output_height, physical->width, physical->height,
      capabilities.max_image_dimension_2d);
  return true;
}

}  // namespace

namespace rex09::graphics::gta4_native {

void InitializeHdrController() {
  std::lock_guard lock(g_hdr_controller_mutex);
  InitializeFrontendHdrControllerLocked();
}

HdrMode GetConfiguredHdrMode() {
  InitializeHdrController();
  return g_configured_hdr_mode.load(std::memory_order_acquire);
}

std::string_view GetConfiguredHdrModeName() {
  return HdrModeName(GetConfiguredHdrMode());
}

bool SetConfiguredHdrMode(std::string_view value) {
  const auto requested = ParseHdrMode(value);
  if (!requested) {
    REX09LOG_ERROR("GTA4HDRPolicy event=reject requested={} reason=invalid-mode", value);
    return false;
  }
  std::lock_guard lock(g_hdr_controller_mutex);
  InitializeFrontendHdrControllerLocked();
  const HdrMode previous =
      g_configured_hdr_mode.load(std::memory_order_acquire);
  const bool transport_enabled = HdrModeNeedsExtendedOutput(*requested);
  if (!rex09::cvar::SetFlagByName("gta4_native_hdr_mode_unified", "true") ||
      !rex09::cvar::SetFlagByName("gta4_native_hdr_mode", HdrModeName(*requested)) ||
      !rex09::cvar::SetFlagByName("vulkan_hdr",
                                transport_enabled ? "true" : "false")) {
    REX09LOG_ERROR("GTA4HDRPolicy event=reject requested={} reason=cvar-write", value);
    return false;
  }
  g_configured_hdr_mode.store(*requested, std::memory_order_release);
  REX09LOG_INFO(
      "GTA4HDRPolicy event=set previous={} configured={} transport={} apply=live",
      HdrModeName(previous), HdrModeName(*requested), transport_enabled);
  return true;
}

void InitializeAntiAliasingController() {
  std::lock_guard lock(g_anti_aliasing_controller_mutex);
  InitializeFrontendAntiAliasingControllerLocked();
}

AntiAliasingMode GetConfiguredAntiAliasingMode() {
  InitializeAntiAliasingController();
  return g_configured_anti_aliasing_mode.load(std::memory_order_acquire);
}

AntiAliasingMode GetActiveAntiAliasingMode() {
  InitializeAntiAliasingController();
  return g_active_anti_aliasing_mode.load(std::memory_order_acquire);
}

std::string_view GetConfiguredAntiAliasingModeName() {
  return AntiAliasingModeName(GetConfiguredAntiAliasingMode());
}

std::string_view GetActiveAntiAliasingModeName() {
  return AntiAliasingModeName(GetActiveAntiAliasingMode());
}

AntiAliasingApplyResult SetConfiguredAntiAliasingMode(std::string_view value) {
  const auto requested = ParseAntiAliasingMode(value);
  if (!requested) {
    REX09LOG_ERROR("GTA4AAPolicy owner=frontend event=reject requested={}", value);
    return AntiAliasingApplyResult::kRejected;
  }

  if(UsesTemporalAntiAliasing(*requested)&&rex09::cvar::GetFlagByName("gpu_plugin")!="gta4-metal"){
    REX09LOG_WARN("GTA4AAPolicy: {} requires the Metal renderer",value);
    return AntiAliasingApplyResult::kRejected;
  }
  if(rex09::cvar::GetFlagByName("gta4_native_upscaler")=="metalfx"&&*requested!=AntiAliasingMode::kMetalFxTaa){
    REX09LOG_WARN("GTA4AAPolicy: MetalFX upscaling includes temporal AA; select Native upscaling before changing AA");
    return AntiAliasingApplyResult::kRejected;
  }
  const auto upscaler = rex09::cvar::GetFlagByName("gta4_native_upscaler");
  if ((upscaler == "fsr3" || upscaler == "dlss") &&
      (UsesSceneMsaa(*requested) || UsesSceneSupersampling(*requested))) {
    REX09LOG_WARN("GTA4AAPolicy: {} requires a single-sample scene; select Native upscaling before {}",
                upscaler, value);
    return AntiAliasingApplyResult::kRejected;
  }
  std::lock_guard lock(g_anti_aliasing_controller_mutex);
  InitializeFrontendAntiAliasingControllerLocked();
  const AntiAliasingMode active =
      g_active_anti_aliasing_mode.load(std::memory_order_acquire);
  const AntiAliasingMode previous_configured =
      g_configured_anti_aliasing_mode.load(std::memory_order_acquire);
  if (UsesSceneSupersampling(*requested) &&
      rex09::cvar::GetFlagByName("gta4_native_upscaler") != "native") {
    REX09LOG_ERROR(
        "GTA4AAPolicy owner=frontend event=reject requested={} reason=upscaler-conflict "
        "upscaler={}",
        value, rex09::cvar::GetFlagByName("gta4_native_upscaler"));
    return AntiAliasingApplyResult::kRejected;
  }
  if (!ValidateSupersamplingSelection(*requested)) {
    return AntiAliasingApplyResult::kRejected;
  }
  const bool apply_live = CanApplyAntiAliasingLive(active, *requested);

  if (!rex09::cvar::SetFlagByName("gta4_native_anti_aliasing_unified", "true")) {
    REX09LOG_ERROR("GTA4AAPolicy owner=frontend event=reject requested={} reason=unified-marker",
                 value);
    return AntiAliasingApplyResult::kRejected;
  }
  if (!apply_live) {
    std::string_view legacy_scene_msaa = "original";
    if (*requested == AntiAliasingMode::kMsaa2x) {
      legacy_scene_msaa = "2x";
    } else if (GetAntiAliasingRoute(*requested).scene_sample_count == 4u) {
      legacy_scene_msaa = "4x";
    }
    // SetFlagByName intentionally records a pending restart even if the value
    // already matches. The active renderer route remains latched separately.
    if (!rex09::cvar::SetFlagByName("gta4_native_msaa", legacy_scene_msaa)) {
      REX09LOG_ERROR(
          "GTA4AAPolicy owner=frontend event=reject requested={} reason=restart-tracking",
          value);
      return AntiAliasingApplyResult::kRejected;
    }
  }
  if (!rex09::cvar::SetFlagByName("gta4_native_anti_aliasing",
                                AntiAliasingModeName(*requested))) {
    REX09LOG_ERROR("GTA4AAPolicy owner=frontend event=reject requested={} reason=canonical-cvar",
                 value);
    return AntiAliasingApplyResult::kRejected;
  }

  g_configured_anti_aliasing_mode.store(*requested, std::memory_order_release);
  if (apply_live) {
    g_active_anti_aliasing_mode.store(*requested, std::memory_order_release);
  }
  const AntiAliasingMode resulting_active =
      g_active_anti_aliasing_mode.load(std::memory_order_acquire);
  const auto route = GetAntiAliasingRoute(resulting_active);
  REX09LOG_INFO(
      "GTA4AAPolicy owner=frontend event=set previous-configured={} requested={} active-before={} "
      "active-after={} apply={} route-fxaa={} route-smaa={} scene-samples={} ssaa-factor={}",
      AntiAliasingModeName(previous_configured), AntiAliasingModeName(*requested),
      AntiAliasingModeName(active), AntiAliasingModeName(resulting_active),
      apply_live ? "live" : "restart", route.presentation_fxaa, route.presentation_smaa,
      route.scene_sample_count, route.supersampling_pixel_factor);
  return apply_live ? AntiAliasingApplyResult::kAppliedLive
                    : AntiAliasingApplyResult::kRestartRequired;
}

}  // namespace rex09::graphics::gta4_native
