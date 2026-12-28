/**
 * @file        bridge016.h
 * @brief       Liberty4Ever: plain functions between the renderer's rex09 code and ReXGlue 0.16
 *
 * The renderer and its copied 0.9 SDK code (namespace rex09) never include
 * 0.16 headers, and 0.16 code never includes rex09 headers. They meet only
 * through these declarations, which use no SDK types.
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace liberty016 {

/** spdlog levels: 0 trace, 1 debug, 2 info, 3 warn, 4 error, 5 critical. */
void Log(int level, const char* category, const char* text, size_t length);

/** Guest memory, set when the driver attaches the title (null before). */
using TranslateFn = uint8_t* (*)(uint32_t guest_address);
void SetGuestTranslation(TranslateFn virtual_fn, TranslateFn physical_fn);
uint8_t* TranslateVirtual(uint32_t guest_address);
uint8_t* TranslatePhysical(uint32_t guest_address);

// ---------------------------------------------------------------------------
// The renderer, implemented on the rex09 side (adapters/renderer09.cpp) and
// driven by the 0.16 graphics driver (driver016.cpp). Every call comes from
// the 0.16 present thread unless noted.
// ---------------------------------------------------------------------------

struct Renderer;

/** Creates the renderer and its Vulkan presenter. Null on failure. */
Renderer* CreateRenderer();
void DestroyRenderer(Renderer* renderer);

/**
 * Gives the renderer the window to present to: an ANativeWindow on Android,
 * null to drop the current one (the app went to the background).
 */
bool SetRendererSurface(Renderer* renderer, void* native_window, uint32_t width, uint32_t height);
void ResizeRendererSurface(Renderer* renderer, uint32_t width, uint32_t height);

/** Starts the guest-facing renderer (render worker). Guest translation must be set first. */
bool AttachRendererTitle(Renderer* renderer);

/** Waits up to timeout_ms for the presenter to ask for a paint; true when it did. */
bool WaitForRendererPaint(Renderer* renderer, uint32_t timeout_ms);
/** True when there is a surface to paint; EndRendererPresent then paints and presents. */
bool BeginRendererPresent(Renderer* renderer);
void EndRendererPresent(Renderer* renderer);
/** Between BeginRendererPresent and EndRendererPresent: 0.16's ImGui overlays (an ImDrawData). */
void RenderRendererOverlays(Renderer* renderer, void* imgui_draw_data);

}  // namespace liberty016

// ---------------------------------------------------------------------------
// Title commands for the game's hooks (any thread). Exported from the driver
// library with C names so the game can reach them with or without linking.
// They act on the renderer the driver created; before it exists they report
// no ABI and accept nothing, which is what the hooks already handle.
// ---------------------------------------------------------------------------
#if defined(__GNUC__)
#define LIBERTY_GTA4_NATIVE_EXPORT __attribute__((visibility("default")))
#else
#define LIBERTY_GTA4_NATIVE_EXPORT
#endif

extern "C" {
LIBERTY_GTA4_NATIVE_EXPORT uint32_t liberty_gta4_native_title_command_abi(uint32_t title_id);
LIBERTY_GTA4_NATIVE_EXPORT bool liberty_gta4_native_submit_title_command(uint32_t title_id,
                                                                         uint32_t abi_version,
                                                                         const void* command,
                                                                         size_t command_size);
LIBERTY_GTA4_NATIVE_EXPORT bool liberty_gta4_native_execute_title_command(
    uint32_t title_id, uint32_t abi_version, const void* command, size_t command_size,
    void* result, size_t result_size);
/** cache_root is UTF-8. */
LIBERTY_GTA4_NATIVE_EXPORT void liberty_gta4_native_initialize_shader_storage(
    const char* cache_root, uint32_t title_id, bool blocking);
/** Guest translation, for the game to set from its 0.16 address space. */
LIBERTY_GTA4_NATIVE_EXPORT void liberty_gta4_native_set_guest_translation(
    liberty016::TranslateFn virtual_fn, liberty016::TranslateFn physical_fn);
/**
 * Where the game's picture is on the screen (rex09::ui::GuestOutputTransform,
 * copied to out when out_size matches), for mapping touches to the game. Any thread.
 */
LIBERTY_GTA4_NATIVE_EXPORT bool liberty_gta4_native_guest_output_transform(void* out,
                                                                           size_t out_size);
/**
 * An RGBA8 texture for the ImGui overlays (touch button icons); the handle is
 * used as its ImTextureID. Null before the renderer runs. UI thread.
 */
LIBERTY_GTA4_NATIVE_EXPORT void* liberty_gta4_native_create_overlay_texture(uint32_t width,
                                                                           uint32_t height,
                                                                           const uint8_t* rgba);
LIBERTY_GTA4_NATIVE_EXPORT void liberty_gta4_native_destroy_overlay_texture(void* texture);
}
