/**
 * @file        gta4_startup.cpp
 * @brief       Liberty4Ever: the 0.9 app's start-up graphics policy, on ReXGlue 0.16
 *
 * Moved from gta4-recomp/src/gta4_app.cpp: GTA4App::OnPreSetup without its
 * runtime configuration (0.16 selects the driver and the network on its
 * own), and the presentation-mode helper. Resolves the upscaler, frame
 * generation, anti-aliasing and HDR combination before the renderer starts,
 * as on 0.9. Called from the app with liberty::ApplyStartupGraphicsPolicy.
 */
#include <mutex>
#include <string>
#include <string_view>

#include <rex09/cvar.h>
#include <rex09/graphics/gta4_native/anti_aliasing_policy.h>
#include <rex09/graphics/gta4_native/hdr_policy.h>
#include <rex09/graphics/gta4_native/supersampling_policy.h>
#include <rex09/logging.h>

#include "gta4_hack_registry.h"
#include "gta4_present_mode_policy.h"

REXCVAR_DECLARE(std::string, gta4_aspect_ratio);
REXCVAR_DECLARE(std::string, gta4_fsr1_quality);
REXCVAR_DECLARE(double, gta4_fsr1_sharpness_reduction);
REXCVAR_DECLARE(bool, gta4_metalfx_frame_generation);
REXCVAR_DECLARE(std::string, gta4_native_anti_aliasing);
REXCVAR_DECLARE(bool, gta4_native_anti_aliasing_unified);
REXCVAR_DECLARE(std::string, gta4_native_frame_generation);
REXCVAR_DECLARE(double, gta4_native_hdr_paper_white_nits);
REXCVAR_DECLARE(double, gta4_native_hdr_peak_nits);
REXCVAR_DECLARE(std::string, gta4_native_upscaler);
REXCVAR_DECLARE(std::string, gta4_present_mode);
REXCVAR_DECLARE(std::string, present_effect);
REXCVAR_DECLARE(double, present_fsr_sharpness_reduction);

namespace {

void SetStartupFlag(std::string_view name, std::string_view value) {
  if (!rex09::cvar::SetFlagByName(name, value)) {
    REX09LOG_WARN("GTA IV graphics configuration could not set {}={}", name, value);
  }
}

void ApplyPresentationMode() {
  const auto configured = rex09::cvar::GetFlagByName("gta4_present_mode");
  const auto policy = gta4::presentation::ResolveMode(configured == "auto" ? "vsync" : configured);
  if (!policy.explicit_mode) return;
  if(rex09::cvar::GetFlagInfo("vsync"))SetStartupFlag("vsync", policy.vsync ? "true" : "false");
  SetStartupFlag("vulkan_prefer_present_mode_fifo", policy.prefer_fifo ? "true" : "false");
  SetStartupFlag("vulkan_allow_present_mode_immediate", policy.immediate ? "true" : "false");
  SetStartupFlag("vulkan_allow_present_mode_mailbox", policy.mailbox ? "true" : "false");
  SetStartupFlag("vulkan_allow_present_mode_fifo_relaxed", "false");
  REX09LOG_INFO("GTA4VSync requested={} enabled={} fifo={} immediate={} mailbox={} apply=live",
              configured, policy.vsync, policy.prefer_fifo, policy.immediate, policy.mailbox);
}

}  // namespace

namespace liberty {

void ApplyStartupGraphicsPolicy() {
  gta4::hacks::ApplySafeModeIfRequested();

  // Resolve the backend-dependent combination before the AA controller latches
  // its active scene configuration. A pending frontend choice cannot change
  // the active render graph until the next launch.
  const bool metal_backend=false;  // 0.16: the Vulkan gta4-native driver only
  const bool vendor_temporal_requested = REXCVAR_GET(gta4_native_upscaler) == "fsr3" ||
                                        REXCVAR_GET(gta4_native_upscaler) == "dlss";
  if (vendor_temporal_requested && false) {
    REX09LOG_WARN("{} requires the native Vulkan renderer; using native resolution on this backend",
                REXCVAR_GET(gta4_native_upscaler));
    REXCVAR_SET(gta4_native_upscaler, "native");
  }
  if (REXCVAR_GET(gta4_native_frame_generation) != "off") {
    if (false) {
      REX09LOG_WARN("{} frame generation requires the native Vulkan renderer; disabled for this launch",
                  REXCVAR_GET(gta4_native_frame_generation));
      REXCVAR_SET(gta4_native_frame_generation, "off");
    } else if (!vendor_temporal_requested) {
      REX09LOG_WARN("Vulkan frame generation requires FSR 3.1 or DLSS temporal reconstruction; "
                  "use its Native preset for native resolution; disabled for this launch");
      REXCVAR_SET(gta4_native_frame_generation, "off");
    } else if (REXCVAR_GET(gta4_present_mode) == "immediate") {
      REX09LOG_WARN("Vulkan frame generation uses synchronized presentation; selecting VSync for this launch");
      REXCVAR_SET(gta4_present_mode, "vsync");
    }
  }
  const auto requested_aa=rex09::graphics::gta4_native::ParseAntiAliasingMode(REXCVAR_GET(gta4_native_anti_aliasing));
  if(!metal_backend){
    if(REXCVAR_GET(gta4_native_upscaler)=="metalfx"){
      REX09LOG_WARN("MetalFX temporal upscaling requires the Metal renderer; using native resolution");
      REXCVAR_SET(gta4_native_upscaler,"native");
    }
    if(requested_aa&&rex09::graphics::gta4_native::UsesTemporalAntiAliasing(*requested_aa)){
      REX09LOG_WARN("Temporal AA requires the Metal renderer; using SMAA on this backend");
      REXCVAR_SET(gta4_native_anti_aliasing,"smaa");REXCVAR_SET(gta4_native_anti_aliasing_unified,true);
    }
    if(REXCVAR_GET(gta4_metalfx_frame_generation)){
      REX09LOG_WARN("MetalFX frame generation requires the Metal renderer; disabled for this launch");
      REXCVAR_SET(gta4_metalfx_frame_generation,false);
    }
  }else if(REXCVAR_GET(gta4_native_upscaler)=="metalfx"||
      (REXCVAR_GET(gta4_metalfx_frame_generation)&&(!requested_aa||!rex09::graphics::gta4_native::UsesTemporalAntiAliasing(*requested_aa)))){
    REXCVAR_SET(gta4_native_anti_aliasing,"metalfx_taa");REXCVAR_SET(gta4_native_anti_aliasing_unified,true);
  }
  if(metal_backend&&REXCVAR_GET(gta4_metalfx_frame_generation)&&REXCVAR_GET(gta4_present_mode)=="immediate"){
    REX09LOG_WARN("MetalFX frame generation uses synchronized presentation; selecting VSync for this launch");
    REXCVAR_SET(gta4_present_mode,"vsync");
  }
  ApplyPresentationMode();
  // This callback owns no application pointer. Registry setters serialize the
  // flag group; swapchain recreation remains on the existing presenter path.
  static std::once_flag presentation_callback;
  std::call_once(presentation_callback, [] {
    rex09::cvar::RegisterChangeCallback("gta4_present_mode",
        [](std::string_view, std::string_view) { ApplyPresentationMode(); });
  });
  rex09::graphics::gta4_native::InitializeHdrController();

  const bool ssaa_active =
      rex09::graphics::gta4_native::UsesSceneSupersampling(
          rex09::graphics::gta4_native::GetActiveAntiAliasingMode());
  const bool fsr1_requested = REXCVAR_GET(gta4_native_upscaler) == "fsr1";
  const bool use_fsr1 = fsr1_requested && !ssaa_active;
  if (fsr1_requested && ssaa_active) {
    REX09LOG_ERROR(
        "GTA4AAPolicy owner=startup event=reject-upscaler upscaler=fsr1 aa={} "
        "reason=ssaa-renders-above-output-resolution",
        rex09::graphics::gta4_native::GetActiveAntiAliasingModeName());
  }
  REXCVAR_SET(present_effect, use_fsr1 ? "fsr" : "bilinear");
  REXCVAR_SET(present_fsr_sharpness_reduction, REXCVAR_GET(gta4_fsr1_sharpness_reduction));
  REX09LOG_INFO(
      "GTA IV native image quality: aa={} upscaler={} fsr1-quality={} "
      "fsr1-sharpness-reduction={} aspect={} present-mode={} hdr-mode={} hdr-transport={} "
      "paper-white-nits={} peak-nits={}",
      REXCVAR_GET(gta4_native_anti_aliasing), REXCVAR_GET(gta4_native_upscaler),
      REXCVAR_GET(gta4_fsr1_quality), REXCVAR_GET(gta4_fsr1_sharpness_reduction),
      REXCVAR_GET(gta4_aspect_ratio), REXCVAR_GET(gta4_present_mode),
      rex09::graphics::gta4_native::GetConfiguredHdrModeName(),
      rex09::cvar::Query<bool>("vulkan_hdr"), REXCVAR_GET(gta4_native_hdr_paper_white_nits),
      REXCVAR_GET(gta4_native_hdr_peak_nits));

}

}  // namespace liberty
