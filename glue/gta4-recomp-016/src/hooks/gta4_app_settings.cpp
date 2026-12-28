/**
 * @file        gta4_app_settings.cpp
 * @brief       Liberty4Ever: the game's 0.9 settings, on ReXGlue 0.16
 *
 * The REXCVAR definitions of the 0.9 app (gta4-recomp/src/gta4_app.cpp) and of
 * the 0.9 window (video mode), extracted by hand from those files so their
 * names, defaults and ranges stay exactly what native.toml and the launcher
 * use. They live in liberty-runtime09's registry, shared with the renderer.
 */
#include <cstdint>
#include <string>

#include <rex09/cvar.h>
#include <rex09/platform.h>

REXCVAR_DEFINE_STRING(gta4_multiplayer_backend, "community", "GTA IV/Multiplayer",
                      "Compatibility service: offline, lan, or community")
    .allowed({"offline", "lan", "community"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_community_url, "http://127.0.0.1:8080", "GTA IV/Multiplayer",
                      "Community session service base URL")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_player_name, "Player", "GTA IV/Multiplayer",
                      "Anonymous LibertyRecomp player name")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_relay_policy, "auto", "GTA IV/Multiplayer",
                      "Peer route policy: auto, direct_only, or relay_only")
    .allowed({"auto", "direct_only", "relay_only"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_UINT32(gta4_lan_discovery_port, 36002, "GTA IV/Multiplayer",
                      "LAN discovery UDP port")
    .range(1, 65535)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_episode_startup_prompt, "retail", "GTA IV/Episodes",
                      "New-episode notification: retail or off")
    // Keep the old spellings loadable so existing configuration files migrate
    // without failing. Both aliases now preserve the retail one-time prompt.
    .allowed({"retail", "new_only", "always", "off"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(install, false, "GTA IV/Installation", "Run the full game installation wizard")
    .lifecycle(rex09::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_BOOL(install_dlc, false, "GTA IV/Installation",
                    "Run the episode installation wizard")
    .lifecycle(rex09::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_STRING(install_game_source, "", "GTA IV/Installation",
                      "Host path of the base-game source preselected in the installation wizard")
    .lifecycle(rex09::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_STRING(install_update_source, "", "GTA IV/Installation",
                      "Host path of the v8 title update preselected in the installation wizard")
    .lifecycle(rex09::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_BOOL(install_check, false, "GTA IV/Installation",
                    "Verify the installed game and episode layouts before launch")
    .lifecycle(rex09::cvar::Lifecycle::kInitOnly);

REXCVAR_DEFINE_BOOL(gta4_diagnostics_skip_user_music, false, "GTA IV/Diagnostics",
                    "Skip the host user-music player during isolated diagnostics")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_aspect_ratio, "auto", "GTA IV/Graphics/Display",
                      "Render aspect: auto follows the display; fixed ratios fit without stretching")
    .allowed({"auto", "original", "16:9", "16:10", "3:2", "4:3", "5:4", "21:9", "43:18", "32:9", "32:10"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_present_mode, "vsync", "GTA IV/Graphics/Display",
                      "Vertical sync: vsync is On; immediate is Off; auto/mailbox are legacy modes")
    .allowed({"auto", "vsync", "fifo", "mailbox", "immediate"});

REXCVAR_DEFINE_UINT32(gta4_frame_limit, REX_PLATFORM_ANDROID ? 30 : 60, "GTA IV/Graphics/Display",
                      "Maximum game and host presentation rate: 0 is unlocked; caps are 30, 40, 60, and "
                      "120 FPS")
    .allowed({"0", "30", "40", "60", "120"});

REXCVAR_DEFINE_STRING(gta4_native_hdr_mode, "off", "GTA IV/Graphics/HDR",
                      "HDR output: off, scRGB, or Auto HDR")
    .allowed({"off", "scrgb", "auto_hdr"});

REXCVAR_DEFINE_BOOL(gta4_native_hdr_mode_unified, false,
                    "GTA IV/Graphics/HDR/Compatibility",
                    "Canonical HDR mode has replaced the legacy Vulkan HDR toggle");

REXCVAR_DEFINE_DOUBLE(gta4_native_hdr_paper_white_nits, 203.0,
                      "GTA IV/Graphics/HDR",
                      "SDR reference white brightness used by scRGB and Auto HDR")
    .range(80.0, 500.0);

REXCVAR_DEFINE_DOUBLE(gta4_native_hdr_peak_nits, 400.0, "GTA IV/Graphics/HDR",
                      "Auto HDR highlight target brightness")
    .range(80.0, 2000.0);

REXCVAR_DEFINE_DOUBLE(gta4_native_auto_hdr_shoulder_start, 0.0,
                      "GTA IV/Graphics/HDR/Advanced",
                      "Normalized luminance where Auto HDR highlight expansion begins")
    .range(0.0, 1.0);

REXCVAR_DEFINE_DOUBLE(gta4_native_auto_hdr_shoulder_power, 2.5,
                      "GTA IV/Graphics/HDR/Advanced",
                      "Auto HDR highlight shoulder exponent")
    .range(1.0, 10.0);

REXCVAR_DEFINE_STRING(gta4_touch_icon_directory,"","GTA IV/Input/Touch","Optional exact directory prepared by the Android icon installer").lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_UINT32(gta4_shadow_map_base_size, REX_PLATFORM_ANDROID ? 256 : 512,
                      "GTA IV/Graphics/Shadows",
                      "Base shadow-map size (512 creates a 4096x4096 point-shadow cache)")
    .range(256, 1024)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_DOUBLE(gta4_shadow_distance_guard_factor, 1.0, "GTA IV/Graphics/Shadows",
                      "Multiplier on the shadow distance owned by the 30 FPS guard")
    .range(0.1, 1.0);

REXCVAR_DEFINE_DOUBLE(gta4_shadow_distance_scale, REX_PLATFORM_ANDROID ? 1.0 : 2.0, "GTA IV/Graphics/Shadows",
                      "Multiplier applied to GTA IV's directional shadow range")
    .range(0.1, 4.0)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_reflection_resolution, REX_PLATFORM_ANDROID ? "original" : "1080p",
                      "GTA IV/Graphics/Reflections",
                      "Reflection resolution preset: original, 1080p, or full")
    .allowed({"half", "quarter", "original", "1080p", "full"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_reflection_resolution_cap, "1440p", "GTA IV/Graphics/Reflections",
                      "Maximum Full reflection resolution: 1080p, 1440p, or display")
    .allowed({"1080p", "1440p", "display"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_mirror_reflection_resolution, "inherit",
                      "GTA IV/Graphics/Reflections/Advanced",
                      "Mirror reflection override: inherit, original, 1080p, or full")
    .allowed({"inherit", "half", "quarter", "original", "1080p", "full"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_water_reflection_resolution, "inherit",
                      "GTA IV/Graphics/Reflections/Advanced",
                      "Water reflection override: inherit, original, 1080p, or full")
    .allowed({"inherit", "half", "quarter", "original", "1080p", "full"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_environment_reflection_resolution, "inherit",
                      "GTA IV/Graphics/Reflections/Advanced",
                      "Vehicle/world environment reflection override: inherit, original, 1080p, "
                      "or full")
    .allowed({"inherit", "half", "quarter", "original", "1080p", "full"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_reflection_aa, "original", "GTA IV/Graphics/Reflections",
                      "Native reflection capture anti-aliasing: original, off, 2x, or 4x")
    .allowed({"original", "off", "2x", "4x"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_reflection_capture_distance, "original",
                      "GTA IV/Graphics/Reflections/Advanced",
                      "Exterior environment capture distance: near (20), original (40), extended (60), or "
                      "far (80)")
    .allowed({"near", "original", "extended", "far"});

REXCVAR_DEFINE_STRING(gta4_native_anti_aliasing, REX_PLATFORM_ANDROID ? "fxaa" : "smaa",
                      "GTA IV/Graphics/Anti-Aliasing",
                      "Anti-aliasing: off, fxaa, smaa, deferred MSAA, or even-factor SSAA")
    // `spatial` remains loadable as a deprecated compatibility alias. It is
    // never exposed by the frontend or accepted by the controller setter.
    .allowed({"off", "fxaa", "smaa", "taa", "metalfx_taa", "msaa2x", "msaa4x", "msaa4x_smaa", "ssaa2x", "ssaa4x",
              "ssaa6x", "ssaa8x", "ssaa10x", "ssaa12x", "ssaa14x", "ssaa16x",
              "spatial"});

REXCVAR_DEFINE_BOOL(gta4_metalfx_frame_generation, false, "GTA IV/Graphics/Display",
                    "MetalFX 2x frame interpolation; requires temporal AA and synchronized display")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_native_frame_generation, "off", "GTA IV/Graphics/Display",
                      "Vulkan frame interpolation: off, fsr3, or dlss; requires FSR 3.1 or DLSS temporal reconstruction")
    .allowed({"off", "fsr3", "dlss"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(gta4_native_anti_aliasing_unified, false,
                    "GTA IV/Graphics/Anti-Aliasing/Compatibility",
                    "Canonical unified anti-aliasing selection has replaced legacy split values");

REXCVAR_DEFINE_STRING(gta4_native_smaa_quality, "high", "GTA IV/Graphics/Anti-Aliasing",
                      "SMAA 1x preset: low, medium, high, or ultra")
    .allowed({"low", "medium", "high", "ultra"});

REXCVAR_DEFINE_STRING(gta4_native_upscaler, "native", "GTA IV/Graphics/Upscaling",
                      "Output upscaler: native, fsr1, MetalFX, FSR 3.1, or DLSS; temporal modes require backend support")
    .allowed({"native", "fsr1", "metalfx", "fsr3", "dlss"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_temporal_upscaler_quality, "quality", "GTA IV/Graphics/Upscaling",
                      "FSR 3.1/DLSS preset; dimensions come from the active provider")
    .allowed({"native", "quality", "balanced", "performance", "ultra_performance"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(gta4_effective_upscaling, "", "GTA IV/Diagnostics",
                      "Actual renderer input, output and spatial scaling status");

REXCVAR_DEFINE_STRING(gta4_fsr1_quality, "quality", "GTA IV/Graphics/Upscaling",
                      "FSR 1 preset: ultra_quality, quality, balanced, or performance")
    .allowed({"ultra_quality", "quality", "balanced", "performance"})
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_DOUBLE(gta4_fsr1_sharpness_reduction, 0.2, "GTA IV/Graphics/Upscaling",
                      "FSR 1 RCAS sharpness reduction in stops")
    .range(0.0, 2.0)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(gta4_force_highest_lod, false, "GTA IV/Graphics/LOD",
                    "Prefer the highest resident model LOD regardless of distance");

REXCVAR_DEFINE_DOUBLE(gta4_model_lod_distance_scale, 1.0, "GTA IV/Graphics/LOD",
                      "Multiplier for the distances at which models switch to lower detail; "
                      "lower values reduce GPU geometry work")
    .range(0.25, 2.0);

REXCVAR_DEFINE_BOOL(gta4_dynamic_draw_distance, false, "GTA IV/Graphics/LOD",
                    "Lower the draw distance while frames miss the frame-rate target, restore it with headroom");

REXCVAR_DEFINE_DOUBLE(gta4_dynamic_draw_distance_min, 0.7, "GTA IV/Graphics/LOD",
                      "Lowest fraction of the configured draw distance the dynamic controller may use")
    .range(0.25, 1.0);

REXCVAR_DEFINE_DOUBLE(gta4_draw_distance_dynamic_factor, 1.0, "GTA IV/Graphics/LOD",
                      "Current dynamic draw-distance factor (managed automatically)")
    .range(0.25, 1.0);

REXCVAR_DEFINE_DOUBLE(gta4_draw_distance_scale, REX_PLATFORM_ANDROID ? 1.0 : 3.0,
                      "GTA IV/Graphics/LOD",
                      "Multiplier applied through GTA IV's built-in world-distance input")
    .range(0.25, 4.0);

REXCVAR_DEFINE_UINT32(gta4_drawable_reference_limit, 20000, "GTA IV/Graphics/LOD",
                      "Drawable-reference capacity used by extended draw distances")
    .range(13000, 40000)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_BOOL(android_pin_hot_threads, false, "GTA IV/Performance",
                    "Keep the busiest threads (renderer stages, game logic) on the big CPU cores");

REXCVAR_DEFINE_BOOL(android_gpu_turbo, false, "GTA IV/Performance",
                    "Keep the Adreno GPU at its highest clock (kgsl power control off, as "
                    "libadrenotools' adrenotools_set_turbo does): more heat and battery use");

REXCVAR_DEFINE_BOOL(android_thermal_log, true, "GTA IV/Performance",
                    "Log the GPU thermal level, clocks and temperature and the CPU clock limits "
                    "every 5 seconds");

REXCVAR_DEFINE_INT32(video_mode_width, 1280, "Display", "Guest video mode width in pixels")
    .range(640, 0x0FFF)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_INT32(video_mode_height, 720, "Display", "Guest video mode height in pixels")
    .range(480, 0x0FFF)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_STRING(resolution, REX_PLATFORM_ANDROID ? "720p" : "", "Display",
                      "Common resolution preset for both guest video mode and startup window (for "
                      "example: 720p, 1080p, 1440p, 4k, 1280x720)")
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);

REXCVAR_DEFINE_DOUBLE(video_mode_refresh_rate, 60.0, "Display",
                      "Guest video mode refresh rate in Hz")
    .range(24.0, 240.0)
    .lifecycle(rex09::cvar::Lifecycle::kRequiresRestart);
