# ReXGlue 0.9.0 → 0.16.1 upgrade

Work branch: `rexglue-0.16`. `main` keeps the working 0.9-based port until the
new SDK runs at least as well; then the branch is merged.

## Where things stand

| | |
|---|---|
| Current SDK | `glue/rexglue-sdk-main`, upstream **v0.9.0** (939 of 1158 upstream files unchanged) plus the port's own work |
| Target SDK | `glue/rexglue-0.16`, upstream **v0.16.1** (December 26, 2026), vendored unmodified at first; its third-party sources are submodules pinned to the commits v0.16.1 uses |
| Game code | `gta4-recomp/generated` (181 MB) was produced by the 0.9 codegen. There is no `default.xex` to run the 0.16 codegen, so this code is kept and a compatibility layer gives it what it expects (see below) |

## Size of the port's own work on top of 0.9.0

- **200 upstream files changed**, about 19,300 lines (`rexglue-upgrade/modified-vs-0.9.0.txt`, largest first). The biggest: `ui/vulkan/vulkan_presenter.cpp` (1,710), `input/sdl/sdl_input_driver.cpp` (953), `kernel/xam/apps/xgi_app.cpp` (818), `kernel/xam/xam_msg.cpp` (810), `input/mnk/mnk_input_driver.cpp` (804).
- **638 files added**, about 161,000 lines (`rexglue-upgrade/added-vs-0.9.0.txt`): the `gta4_native` renderer (197 files), the Metal renderer (72, not needed on Android), graphics/system/input unit tests, Android controls.
- **19 upstream files removed** (`rexglue-upgrade/removed-vs-0.9.0.txt`).
- The game application itself, `gta4-recomp/src` (3.2 MB), and the Android app (`os/android`).

## What changed upstream between 0.9 and 0.16

About 2,000 files changed (+276,000 / −379,000 lines). The tree was reorganized: `graphics` → `gpu/xenos`, `input` → `hid`, `audio` → `apu`, `core` → `base`, cvars → a settings registry (`rex/setting.h`, `settings_registry.h`), modules declared with `REX_SERVES`/`REX_NEEDS`, new exit codes, a reloadable runtime, and official **Android ARM64** support (API 34 in its preset; `rexglue_add_android_apk`). 153 of the 200 files the port changed no longer exist at the same path (`rexglue-upgrade/modified-map-0.9-to-0.16.tsv`), so the port's changes are carried over by hand, not merged.

Upstream fixes this upgrade is mainly for:
- **Threads** (0.13–0.14): critical sections and auto-reset signals hand off to queued waiters; a writer is woken when an exclusive reader/writer lock is released; timed waits back off instead of sleeping the whole timeout; zero-delay yields don't sleep on POSIX; POSIX thread parking fixes. The December 28 reports show guest threads spinning thousands of times per 5 s and about 3.8 CPU cores busy.
- GPU and SPIR-V fixes, render target transfer savings, large-texture validity (0.15–0.16), codegen instruction fixes (0.16.1; these need the 0.16 codegen and therefore `default.xex`).

## Generated game code compatibility

The generated files define their own macros (`REX_LOAD_U32`, `REX_FUNC_PROLOGUE`, `DEFINE_REX_FUNC`, …) in `gta4_init.h`, and the 0.16 codegen still emits the same macro names. They include these 0.9 headers, which moved in 0.16: `rex/ppc.h`, `rex/image_info.h`, `rex/logging.h`, `rex/chrono/clock.h`, `rex/perf/counter.h`, `rex/thread/mutex.h`, `rex/system/mmio_handler.h`. Phase 1 adds forwarding headers for them and checks that `PPCContext` and the function-mapping table keep the layout the generated code was compiled against.

## Progress

- **Phase 1 — done, December 28.** 0.16.1 vendored and compiling for Android ARM64 at API 29 on GitHub (`ReXGlue 0.16 build`, job `sdk`); Android 10 fixes so far: `backtrace()` (crash handler) and `renameat2()` (file moves), plus `REXGLUE_SKIP_HOST_TOOL`. The generated game code compiles against 0.16 through `tools/rexglue016/adapt_generated.py` (job `generated-code`, all 91 files).
- **Phase 2 — next.** Our core changes on 0.9 to carry over: 71 files, about 7,900 lines (kernel/XAM, threads, memory, files, settings). Notable: the multi-object wait that sleeps instead of polling (`threading_posix.cpp`), Bionic without robust mutexes, the Android audio and thread fixes.

## Phase 2 file by file (core)

| 0.9 file (port's change) | Decision | 0.16 place |
|---|---|---|
| `core/threading_posix.cpp` — multi-wait without polling, no robust mutexes on Android | **in 0.16** (waiter registration and signal handoff) | `base/threading_posix.cpp` |
| `core/threading_posix.cpp` — no SCHED_FIFO on Android | **carried over** | `base/threading_posix.cpp` |
| `core/memory_posix.cpp` — NOREPLACE fallback, no `/proc/self/maps` per commit | **in 0.16** | `base/memory_posix.cpp`, `memory_posix.h` |
| `core/memory_posix.cpp` — memfd when ashmem refuses 4.5 GB (Samsung Android 17) | **carried over** | `base/memory_posix.cpp` |
| `core/exception_handler_posix.cpp` — forward foreign faults to debuggerd | **in 0.16** (`ForwardUnclaimed`) | `base/exception_handler_posix.cpp` |
| `core/clock_posix.cpp`, `core/fiber_posix.cpp`, `thread/fiber.h` | macOS only, skipped | — |
| `core/filesystem_posix.cpp` — executable path via `dladdr`; content URIs | **in 0.16** (Android support, content URIs) | `base/` |
| `core/filesystem.cpp` — `REX_RESOURCES_DIR` | phase 5 (app resources) | — |
| `core/logging.cpp` — logcat sink, diagnostics policy | phase 4 | — |
| `core/cvar.cpp` — launch-only and persisted values | phase 5 (0.16 settings registry; `SetLaunchOnlyFlag` for Compatibility mode) | `base/settings` |
| `core/socket_posix.cpp`, `system/xsocket.cpp`, `kernel/xam/xam_net.cpp`, `apps/xlivebase_app.cpp`, `xam_msg.cpp`, `xam_voice.cpp` — LAN/community multiplayer, WinSock errors | later (network), after the game runs | `base/`, `xam/` |
| `kernel/crt/memory.cpp`, `crt/string.cpp` — 32-bit guest sizes | **in 0.16** (`u32` sizes in the shims) | `kernel/shim/` |
| `kernel/xboxkrnl/xboxkrnl_threading.cpp` — spin before yield, yield counters | **carried over** | same, + `rex/kernel/xboxkrnl/yield_stats.h` |
| `kernel/xboxkrnl/xboxkrnl_threading.cpp`, `system/xthread.cpp` — priorities to nice | not carried (never active: `ignore_thread_priorities` on) | — |
| `system/xthread.cpp` — thread start log line | phase 4 | — |
| `system/lzx.cpp` + libmspack patch — streaming XMem LZX decoder | **carried over** | `filesystem/lzx_persistent.cpp`, `rex/filesystem/lzx_persistent.h` |
| `system/xfile.cpp`, `xfile.h` — position rules, destination checks, scatter offset 0 | **carried over** | `kernel/object/file_object.cpp` |
| `kernel/xboxkrnl/xboxkrnl_io.cpp` — no-offset reads use the current position, APC before event | **in 0.16** | same |
| `kernel/xboxkrnl/xboxkrnl_io.cpp` — per-request event replaces the file event; quiet optional cache probes; read telemetry | event: 0.16 behaviour kept; logging/telemetry: phase 4 | — |
| `system/xam/content_manager.cpp`, `user_profile.cpp`, `xam_user.cpp`, `xam_content*.cpp` — saved-game and marketplace roots, XUID profile folders, legacy folder migration, marketplace allowlist | phase 5: the app must point 0.16 at the same folders so existing saves and settings are found | `xam/` |
| `system/kernel_state.cpp`, `kernel_state.h` — bound host worker for blocking work (arbitration HTTP) | later (network) | — |
| `system/runtime.cpp` — data-file mods, update mount, saved-game root, transition diagnostics | phase 5 (0.16 VFS overlays and layered mounts) | `app/` |
| `system/xmemory.cpp`, `xmemory.h` — heap locks and access epoch for the renderer | phase 3 | `kernel/memory.cpp` |
| `kernel/xam/apps/xgi_app.cpp` — GTA IV's 0x10-byte request size | to check against 0.16 (next) | `xam/app/` |
| `system/achievement_manager.cpp` — secret flag, remote unlock import, launcher snapshot | phase 5 | `xam/achievement_manager.cpp` |
| `filesystem/devices/*`, `virtual_file_system.cpp` — SVOD cycle checks, journaled overlays, path resolution | to check against 0.16's rewritten filesystem (next) | `filesystem/` |
| `system/gpu_plugin_loader.cpp`, `interfaces/graphics.h` — native renderer bridge | phase 3 | `gpu/` |

## Phase 3 design — the `gta4_native` renderer on 0.16

**What the renderer is.** It does not emulate the Xenos GPU. Hooks in the game (`gta4-recomp`) turn GTA IV's own Direct3D-level calls into "title commands" that the renderer executes with Vulkan directly. On 0.9 it is a GPU plugin that replaces the whole `IGraphicsSystem` (`Gta4NativeGraphicsSystem`: `SetupPresentation`, `SetupGuestGpu`, `GetTitleCommandAbi`/`SubmitTitleCommand`/`ExecuteTitleCommand`, `InitializeShaderStorage`), with its own Vulkan instance, device and presenter from the port's heavily changed 0.9 `ui/vulkan` code (about 16,000 lines: native offscreen queue, performance queries, present pacing, HDR and upscaling paths).

**How 0.16 does it.** A graphics driver is a module (`REX_SERVES(IDriverModule)`, `DriverRegistration{DriverType::kGraphics, name, family, create}`) whose driver implements `rex::gpu::IGraphicsDriver`: `SetSurface(NativeWindow)`, `AttachTitle(TitleInfo, IPhysicalMemory, IPhysicalWriteWatch, IGuestInterrupts)`, `WaitForFrame`, `ResizeSurface`, `BeginPresent`/`EndPresent`, overlay drawing. 0.16's own Vulkan host classes are internal and do not have the port's additions.

**Decision.**
1. `gta4_native` becomes a 0.16 graphics driver module, `rexgpu-gta4-native`, driver name `gta4-native`, in `glue/rexglue-0.16/src/gpu/gta4_native`, built only with the option `REXGLUE_GTA4_NATIVE` so the stock build stays green while it is ported.
2. It keeps **its own copy of the port's 0.9 Vulkan host** (instance, device, provider, presenter, submission tracker, upload pools, immediate drawer) instead of 0.16's: the renderer depends on the port's additions, and the presenter changes are exactly what was tuned on phones. The copy lives in a private include root and namespace (`rex09::ui` style renaming) so it cannot collide with 0.16's `rex/ui` headers.
3. The same goes for the 0.9 Xenos and texture headers it uses (`graphics/xenos.h`, `pipeline/texture/{util,info,conversion}`): a private copy, because 0.16 reorganized them and the renderer only needs the definitions.
4. Real adaptation points, written against 0.16: settings (0.9 `REXCVAR_*` → 0.16 settings registry, through a small adapter), logging, guest memory access and write watch (`IPhysicalMemory`/`IPhysicalWriteWatch` instead of `memory::Memory`), the function dispatcher used by hooks, presentation (`BeginPresent`/`EndPresent` driving the port's presenter), and the title command entry points, published as a Liberty4Ever interface the game hooks look up instead of `IGraphicsSystem`.
5. Work order: copy the renderer and the 0.9 host into the 0.16 tree behind the option; add a CI job that builds it; fix compile errors area by area (host copy first, then renderer core, then the adapters); then connect it to the module system.

**As built (December 28).**
- Module **`rexgpu-xenos-gta4-native`** (0.16 builds a graphics module name as `rexgpu-<family>-<driver>`), driver **`gta4-native`**, family `kXenos` (the game's app info must ask for the Xenos family, otherwise 0.16 starts no graphics driver at all). Source: `driver016.cpp`, the only file of the driver that includes 0.16 headers besides `compat09/adapters/bridge016.cpp`.
- The driver implements `IXenosGraphicsDriver`; ring buffer and register calls are no-ops, as the 0.9 renderer did (the game's hooks drive it, the command stream is not executed). 0.16's ImGui overlays are not drawn.
- `compat09/adapters/renderer09.cpp` (rex09 side) owns `Gta4NativeGraphicsSystem`, its presenter and `DriverWindow`, a minimal `rex09::ui::Window` that makes the 0.9 `AndroidNativeWindowSurface` from the `ANativeWindow` 0.16 provides. `compat09/adapters/window09.cpp` keeps only the presenter-facing part of the 0.9 window (surface attach, size, paint).
- Present thread: `WaitForFrame` sleeps on the presenter's paint requests (immediate or timed); `BeginPresent` is true only when one is pending; `EndPresent` paints. The 0.16 present loop thus runs at the presenter's pace.
- Game hooks: exported C functions `liberty_gta4_native_title_command_abi`, `_submit_title_command`, `_execute_title_command`, `_initialize_shader_storage`, `_set_guest_translation` (bridge016.h). Phase 5 points the hooks at them and sets the guest translation from the 0.16 address space (`GuestPtr` arithmetic, including the 0xE0000000 offset).
- The renderer reads guest memory through `rex09::memory::GuestMemoryView` (`compat09/guest_memory_view.h`) instead of the 0.9 memory system; new entry point `SetupGuestGpu016()`.
- Status: `librexgpu-xenos-gta4-native.so` builds and links on Android in CI (`--no-undefined`), run 52292525638. Next: phase 4.
- Shader tables: `LibertyRecompLib/shader/shader_cache.cpp` and the override cache generated by `tools/gta4_shader_override_compiler.py` (copied from the 0.9 SDK) with DXC/glslang, as in the main APK workflow.

## Phase 4 area by area (December 28)

0.16 rebuilt audio (`src/apu` mixes every stream into a pull callback; the guest client loop is `src/kernel/apu.cpp`), input (`src/hid` drivers merged by the input system) and the window/event layer (`src/ui`). Port changes were compared with that design one by one:

| Area | Port change (0.9) | Decision on 0.16 | Where |
|---|---|---|---|
| Audio | queue depth 32 on Android (`audio_maxqframes`; 16 stuttered, 64 lagged ~340 ms) | ported: `apu.max_queued_frames` defaults to 32 on Android | `include/rex/apu/audio_system.h` |
| Audio | adaptive rebuffer after dropouts (`audio_adaptive_buffer`, `AudioRebufferPolicy`) | ported into the 0.16 mix, per stream (`apu.adaptive_buffer`) | `src/apu/rebuffer_policy.h`, `audio_system.cpp` |
| Audio | AAudio normal mode unless `audio_low_latency` | ported: `apu.android_low_latency`, SDL hint set before audio init | `src/apu/sdl3/sdl3_audio_driver.cpp` |
| Audio | audio threads at `ANDROID_PRIORITY_AUDIO` (-16) | ported for the mix thread and the guest Audio Worker | `audio_system.cpp`, `src/kernel/apu.cpp` |
| Audio | silent paced fallback, stereo-first open, pause/flush, unregister race fix | already in 0.16 (driver "none" runs on a timer; stereo reopen; stream lock on unregister) | — |
| Audio | XMA: kicked-only decode, synchronous kick, consume-only tails, loop-start skip, split frame headers, invalid packet guard | already in 0.16 (`src/kernel/xma`: inline decode on kick, `IsConsumeOnlyContext`, `loop_start_skip_pending_`, `has_split_header_frame`); checked by ear in the phone test | — |
| Audio | handoff traces, transition recorder hooks | not ported (investigation tools) | — |
| Controls | touch: SDL fingers as a separate multi-pointer stream, direct screens only, no touch/mouse synthesis | ported: the SDL3 UI driver now emits `TouchEvent` (device, finger, pixels, pressure, time) to every UI listener; SDL synthesis off | `src/ui/sdl3/sdl3_ui_driver.cpp`, `include/rex/ui/ui_event.h` |
| Controls | touch overlay, gyro, absolute pointer service | game side (gta4-recomp); phase 5 subscribes it to the UI listener | — |
| Controls | stick sensitivity, response curve, trigger deadzone, inverts, rumble strength | ported as `hid.*` settings applied after 0.16's deadzones | `include/rex/hid/input_system.h`, `src/hid/merge.cpp`, `input_system.cpp` |
| Controls | Y axis by negation instead of `~v` (centered = 0, not -1) | ported | `src/hid/sdl3/sdl3_input_driver.cpp` |
| Controls | hot-plug inventory, guide button, rumble kept alive | 0.16 handles add/remove events and guide; rumble renewal past 65 s: deferred | — |
| Controls | `AndroidInputDriver` (NDK AInput) | not ported: never instantiated in the port (SDL is the Android path) | — |
| Controls | mouse/keyboard driver, Sony feedback, PS4/Switch/iOS drivers | not for Android; DualSense features revisit after the phone test | — |
| Power | Thermal Guard, perf hint, thread pinning, frame-wait hook (gta4-recomp/src/android) | game side. They need from the runtime only the port's settings (0.9 `REXCVAR_*`, `SetFlagByName`, `SaveConfig`, change callbacks) and the launcher's settings bridge. Phase 5: the game keeps the rex09 settings registry (already in compat09 for the renderer) and maps the 0.9 names the launcher writes to 0.16 keys (below). The stale-object guard uses 0.9 `Runtime::instance()`/`memory::Memory` and needs a 0.16 rewrite | phase 5 |
| Diagnostics | logcat sink | ported: the 0.16 "debugger" sink is an spdlog Android sink with the `LibertyRecomp` tag. The renderer writes its 0.9-format lines to logcat directly and no longer forwards them on Android (no duplicates) | `src/base/logger.cpp`, `compat09/adapters/runtime09.cpp` |
| Diagnostics | quiet optional cache probes | ported: a missing `cache:`/`cache0:`/`cache1:` file logs at debug, not as a warning | `src/kernel/xboxkrnl/xboxkrnl_io.cpp` |
| Diagnostics | thread start/priority lines, streaming read telemetry (marked TEMP) | not ported (no report parses them) | — |

**Settings the launcher writes (0.9 names) → 0.16 keys, for the phase 5 bridge:** `audio_maxqframes` → `apu.max_queued_frames`; `audio_adaptive_buffer` → `apu.adaptive_buffer`; `audio_low_latency` → `apu.android_low_latency`; `audio_mute` → `apu.mute`; `guide_button` → `hid.guide_button`; `gamepad_left_deadzone`/`gamepad_right_deadzone` → `hid.left_stick_deadzone`/`hid.right_stick_deadzone`; `gamepad_left_sensitivity`/`gamepad_right_sensitivity` → `hid.left_stick_sensitivity`/`hid.right_stick_sensitivity`; `gamepad_response_curve` → `hid.stick_response_curve`; `gamepad_trigger_threshold` → `hid.trigger_threshold`; `gamepad_invert_{left,right}_{x,y}` → `hid.invert_{left,right}_{x,y}`; `gamepad_rumble_strength` → `hid.rumble_strength`.

## Phase 5 plan — the game on 0.16 (December 28)

**What 0.16 expects.** A title is a `rex::app::TitleApp` subclass given the recompiled image as a `kernel::RecompiledModule`; `REX_TITLE_APP` defines `main`, and on Android `SDL_main`, which SDL's activity calls in `libmain.so`. The app picks settings in `OnConfigure`, hooks the title in `OnTitleLaunch`/`OnTitleExit`, and reaches the systems through `GetGraphics/GetAudio/GetInput/GetUI`. Hooks are `REX_EXPORT`/`DEFINE_REX_FUNC` overrides resolved by name, as on 0.9. 0.16's own APK packaging (`rexglue_add_android_apk`, activity `dev.rexglue.app.ReXActivity`, API 34, debug key only) is not used: the port keeps its Gradle app (`os/android`, `LibertyActivity extends SDLActivity`, launcher, release signing, Android 10).

**What the 0.9 game uses** (gta4-recomp/src, 97 files, about 50,600 lines): logging (32 files), the 0.9 settings (`REXCVAR_*`, `SetFlagByName`, `GetFlagByName`, `Query`, change callbacks: 23 files), `rex::Runtime::instance()` for memory and kernel state (22 files), the port's XAM additions (multiplayer, sessions, profiles: about 160 uses), the absolute pointer / touch presentation service, input traces, the renderer's title commands, the 0.9 window/ImGui for dialogs, filesystem devices (host path, STFS, disc image) and folders.

**Order of work** (each step built by the CI job **gta4-app**, which builds `libmain.so` for Android against the SDK with `--no-undefined`):
1. **App skeleton** — `glue/gta4-recomp-016`: a CMake project that adds the SDK with `add_subdirectory` (the 0.16 consumer pattern), copies the 0.9-generated code into the build folder and adapts it (the adapter now also emits `GetRecompiledModule()`), and builds `libmain.so` from it with `Gta4App` (`gpu.driver` = `gta4-native` at the title layer). No hooks yet. *Done December 28: `libmain.so` (42 MB) links on Android with `--no-undefined` (run 52302565965). The only gaps were the CRT replacements, renamed `rexcrt_*` → `rexshim_*` in 0.16 (mapped by the adapter), and `GTA4_StaleChildGuard`, the first hook ported (`src/android/stale_object_guard016.cpp`).*
2. **Game-side compatibility layer** — design note: the renderer and the game read the same 0.9 options (`gta4_*` cvars, many defined in the renderer's own option files) and the renderer keeps the rex09 settings registry inside its driver library with hidden symbols. One registry must serve both, so the rex09 settings registry (and the rex09 logging registry) move into a small shared library both link, exporting only that API; the game hooks then build against the rex09 headers for settings and logging and against 0.16 for kernel and memory.
   *Done December 28 (run 52308259333, all jobs green):* `liberty-runtime09` (shared library in `src/gpu/gta4_native/CMakeLists.txt`) holds the rex09 settings registry, log categories, diagnostics policy, clock, folders and thread names; its headers keep default visibility (`#pragma GCC visibility push(default)`) and every `REXCVAR_DEFINE_*` storage function is exported, so a cvar defined in the renderer is read by the game and the reverse. The game app is named `LibertyRecomp` (0.16 app folder = the 0.9 folder) and loads `native.toml` in `OnConfigure` (`src/settings_bridge016.cpp`), which also defines the 16 launcher names now owned by 0.16 systems and forwards them (file layer at start, runtime layer on change). `src/renderer_bridge016.*` finds the renderer's exports in the loaded driver module (`dlopen` with `RTLD_NOLOAD`) and hands it guest memory in `OnTitleLaunch` (physical addresses through the 0xA0000000 view).
   Next for the hooks: a game compat include root with a `rex09/runtime.h` facade (`Runtime::instance()->memory()` → guest memory view, `->graphics_system()` → an object whose title-command methods call the renderer bridge), so the hook files port with the same rename tool as the renderer (`rex::` → `rex09::` for 0.9 SDK names, 0.16 for kernel/memory).
   *Hooks, December 28 (run 52316688029, all jobs green, `libmain.so` 69 MB):* `tools/rexglue016/port_game_source.py` copies game files into `glue/gta4-recomp-016/src/hooks` with the rex09 rename, maps `memory::PageAccess`/`memory::GuestPtr` to 0.16, renames the 0.9 log macros to `REX09LOG_*` (`compat09/rex09/logging/macros_game.h`; 0.16's `REXLOG_*` stay as they are) and shadows renderer headers with inline log calls in `compat/`. `LIBERTY_REX09_NO_GLOBAL_NAMES` hides the 0.9 global aliases (`u32`, `PPCContext`) in game files. Facades in `compat/rex09`: `runtime.h` (memory = the title's 0.16 `GuestAddressSpace`, which has the 0.9 calls; graphics = renderer bridge; window size; user folder) and `system/kernel_state.h`. Ported: renderer hooks, aspect/HUD, presentation hooks and options, font selection trace, frontend menu, Android power/pinning/frame wait, stale-object guard; the 0.9 app's settings and AA/HDR controllers were extracted from `gta4_app.cpp`. `src/hooks/pending016.cpp` holds marked stand-ins for touch, quick save, 64-player alias and Sony features until their files move. Still to do: the 0.9 app's start-up tasks (`GTA4App::OnPostSetup`: live cvar watcher, mobile settings callbacks, presentation/touch init, user music, frontend config path, content allowlist) and the remaining files (input, touch, streaming, motion, audio extras, installer, XAM/multiplayer).
   Original text of this step: (`glue/gta4-recomp-016/compat`): the 0.9 APIs the hooks call, implemented on 0.16 — logging macros → 0.16 log categories; settings → the rex09 registry shared with the renderer (one `native.toml`, the format the launcher writes) plus the 0.9→0.16 name map of phase 4 applied at start and on change; `Runtime::instance()`-style access → the running `TitleRuntime` (memory view, kernel objects); guest translation → `liberty_gta4_native_set_guest_translation` set in `OnTitleLaunch` from the 0.16 address space.
3. **Hooks by area**, smallest dependency surface first: renderer title commands (graphics->X → `liberty_gta4_native_*`), frame pacing and power (Thermal Guard, perf hint, thread pinning), frontend/menus, streaming, input and touch (the overlay listens to `IUISystem::AddEventListener` for `kTouch`), audio extras, then the XAM/multiplayer additions (rebuilt on 0.16's `src/xam`).
   *December 28, later:* touch controls, input, streaming, motion, population, transitions, loading screens, LZX, audio extras, the launcher JNI bridge, quick save and achievements, button prompts (VFS overlay), episodes (`kernel.marketplace_root` = `<install>/dlc`) and data mods (VFS overlays) are ported; the 0.9 Android build settings (fused vmaddfp, `-ffp-contract=off`, 16 KB pages, `-Bsymbolic-functions`, symbol order, ThinLTO, PGO option) apply to the 0.16 game. Not ported, by decision: Sony gesture features (not on Android), the 64-player and online layers (multiplayer skipped), the PC keyboard/mouse sampling (0.16 maps it onto the pad), `dlc_layout.cpp` (unused on 0.9). Next: APK packaging — the 0.16 libraries, the launcher, and `liberty_install` built on its own from the 0.9 tree with hidden symbols.
   **Decision (December 28): multiplayer is skipped for the 0.16 release.** The first 0.16 build ships single-player only: the multiplayer, session, voice and text-chat additions stay as stand-ins (offline, as on a console with no network). They come back later as an update to the same app, not a separate APK, so the game data, saves and shader cache stay in one place.
4. **Folders and content**: saves, profile and marketplace roots at the 0.9 locations; data mods as VFS overlays; achievements.
5. **APK**: stage the 0.16 libraries (`librexbase`, `librexkernel`, `librexgpu`, driver modules `librexgpu-xenos-gta4-native`, `librexapu-sdl3`, `librexhid-sdl3`, `librexui-sdl3`, SDL3, …) into the Gradle app, update `package_release.py`'s library list, and add a workflow that builds an unsigned test APK from this branch. Then the single phone test.

## Phases

1. **Base** — vendor 0.16.1, build it for Android ARM64 on GitHub (`.github/workflows/rexglue-016.yml`), keep Android 10 (API 29) if the SDK allows it, and add the compatibility layer for the generated code.
2. **Core** — threads, memory, kernel, files and settings; the port's kernel/XAM changes; the upstream thread fixes come in here.
3. **Renderer** — `gta4_native` on the 0.16 GPU layer (the largest phase).
4. **Audio, controls, power** — audio, touch/gamepad/mouse, ADPF and Thermal Guard, diagnostics.
5. **App** — `gta4-recomp` on the 0.16 module system, the Android launcher, then one test on a phone with a 10-minute report.

Each phase must compile on GitHub before the next starts. The phone test happens once, at the end.
