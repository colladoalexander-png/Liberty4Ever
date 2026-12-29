# Liberty4Ever — Changelog

Unofficial Android port of the Xbox 360 version of **Grand Theft Auto IV**, built through static recompilation (ReXGlue SDK).
Liberty4Ever continues the work of **vaduur** (LibertyRecompAndroid) and **XHYN** (XHYN IV, r2 Test12).

> ⚠️ You need your own **Xbox 360 copy of GTA IV (USA)** with **Title Update 8**. No game files are included or provided.

---

## 📱 Requirements

| | Minimum | Recommended |
|---|---|---|
| **Adreno GPU** | Adreno 610 or newer (with the bundled Turnip driver) | Adreno 650 or newer |
| **Mali GPU** | Mali-G57 or newer (Valhall) | Mali-G610 or newer |
| **Samsung Xclipse** | Xclipse 920 or newer | Xclipse 940 or newer |
| **RAM** | 4 GB | 8 GB |
| **Android** | 10 or newer | 12 or newer |

Two builds are published for every version:

- **`armv8.2`**: optimized for recent phones (Snapdragon 855 / Exynos 9820 / Dimensity 1000 and newer).
- **`generic`**: works on any 64-bit phone. **Use this one on entry-level phones.**

From v1.4 on, files are named `Liberty4Ever-<version>-<architecture>.apk`, for example `Liberty4Ever-v1.4-armv8.2.apk`. Both are optimized (PGO) builds.

---

## 🔜 Next

### In progress (not released yet)

**GPU drivers updated** (December 22, 2026)

- **Turnip 27.0.0-R4** (StevenMXZ, Mesa upstream, Vulkan 1.4.370) is the new bundled driver for Adreno 6xx, 7xx and 8xx, including the Snapdragon 8 Elite. **Automatic** now picks it on every admitted Adreno GPU.
- **Turnip 26.3.0-R6** stays available as **"previous"**, in case a game behaves worse with R4.
- **PanVK Kbase 26.3.1** replaces PanVK RC3 for Mali. RC3 only admitted the Mali-G615 on Android 15; 26.3.1 is one universal build for Bifrost (G52, G71, G72, G76…), Valhall (G57, G68, G77, G78, G610, G710) and the 5th generation (G615, G715, G720, G725, G925, G1), from **Android 10**. Mali-G2 is not supported yet. It is still experimental: the game checks the Vulkan features it needs and falls back to the system driver if they are missing.
- **RADV Xclipse 1.9.5** is added for Samsung Xclipse GPUs (530 to 960). **RADV 1.8** stays as **"previous"**.
- Removed: PanVK RC3, RADV Xclipse 1.6 and the experimental ESMERINGHOY build (replaced by the drivers above). A saved choice of one of them switches to Automatic.
- The new packages are **not stored in the repository**: the build downloads them from their official release pages and checks each one against its SHA-256 (`os/android/drivers.lock.json`, `tools/fetch_drivers.py`). A manual workflow, **GPU driver manifest**, lists the hash of every file inside each package.
- Proprietary Qualcomm drivers extracted from phone firmware are **not** included: they cannot be redistributed.

**Steadier 30 FPS** (December 22, 2026)

- With the 30 FPS cap, the game surface now asks the screen for **60 Hz** (the smallest supported multiple of at least twice the cap) instead of 30 Hz. On phones whose screen could drop to 30 Hz (LTPO/VRR, like the Galaxy S24 Ultra), a frame that took a little more than 33 ms waited a whole extra refresh and was shown at 66 ms, so the game fell to **15 FPS**: a December 22 report spent about 40 seconds there. Now a late frame is shown at 50 ms. The cap itself does not change. The display line in the log now also reports the surface rate.
- **"Lower display refresh"** (also turned on by **Balanced settings**) asked the screen for the lowest rate that matched the cap, which is exactly 30 Hz for 30 FPS, and that window request overruled the 60 Hz surface request: the December 22 test reports still showed late frames at 67 ms. With a cap of 30 FPS or less it now picks the lowest matching rate of **at least twice the cap** (60 Hz for 30 FPS) when the phone has one. The setting's description says so.

**Sun shadows: no more flicker** (December 28, 2026)

- **Bug (introduced in v1.4):** the Medium and High presets redrew the sun shadow map only every 3 and every 2 frames. GTA IV's shadow map follows the camera, so a map kept for a few frames no longer lines up with the scene: in play the shadows **flickered** a lot (cutscenes, with a slow camera, looked fine), and the frames that did redraw them took longer than the others, which added frame-rate drops. Reported by the tester on December 28.
- The every-N option is removed. **Sun shadows** is now a simple switch: **every frame** or **off**. Presets: Low and Medium **off**, High and Ultra **every frame**.
- Saved settings are fixed once when the launcher opens: every 2 frames becomes every frame, every 3 or 4 frames becomes off. The same one-time step turns **Thermal Guard** on, because settings saved by an older preset kept it off even though every preset now turns it on.

**Shorter error logs** (December 28, 2026)

- A texture that stays unavailable used to log an error on every draw: the December 28 session logged about 15,000 of them in two minutes (the same 4 textures), and the log rotation then dropped minutes 3 to 17 of the session. Now each texture logs its first 3 failures, then a running total every 2,000. The cause of those 4 textures is still under investigation.

**ReXGlue 0.16.1 upgrade started** (December 28, 2026, branch `rexglue-0.16`)

- The runtime the port is built on (ReXGlue SDK) is still **0.9.0** from July; upstream is at **0.16.1** (December 26). Between them the SDK was reorganized (about 2,000 files) and gained thread fixes that matter for heat and CPU use, GPU fixes and official Android ARM64 support.
- Work happens on the branch `rexglue-0.16`, so `main` keeps the current working port. Plan, measurements and file lists: `docs/REXGLUE_UPGRADE.md` and `docs/rexglue-upgrade/`.
- Phase 1: ReXGlue 0.16.1 is vendored unmodified in `glue/rexglue-0.16` (its third-party sources are submodules pinned to the commits v0.16.1 uses; the 131 MB of Windows PowerPC binutils it ships for its own tests are left out). A new workflow, **ReXGlue 0.16 build**, compiles it for Android ARM64 on every push to the branch.
- **The game code can stay as it is.** The 94 recompiled files (181 MB) were generated by the 0.9 recompiler and there is no `default.xex` to run the 0.16 one. They only include `gta4_init.h`, so `tools/rexglue016/adapt_generated.py` rewrites that header and the image and registration files for 0.16: the new SDK headers, the 0.16 names of the register methods (`compare` → `Compare`, the flush mode methods, `kVectorMaskL`…), the 0.16 forms of the function definition, indirect call and timebase macros, and the image description (`rex::ppc::PPCImage`). Memory-mapped I/O takes the 0.16 form, and the 0xE0000000 view follows the 0.16 physical offset option (off on Android with 4 KiB pages, as before). Ten vector helpers that 0.16 replaced, and the 2:10:10:10 pack limits, are kept exactly as in 0.9, and so is the lock around guest interrupt-disabled sections, so the recompiled code computes exactly what it computes today. The vector tables were checked byte for byte: identical in both versions.
- **All 91 files of the game code now compile against ReXGlue 0.16** with the Android arm64 compiler (GitHub, December 28). The first run compiled 86 of them; the other 5 needed the MMIO and pack-limit changes above. The workflow checks all of them on every change.
- **Keeping Android 10:** ReXGlue 0.16 targets Android 14, but the port keeps building for Android 10 (API 29). First change for that: the crash handler used `backtrace()`, which Android only has from Android 13; below that it now walks the stack with the unwinder. Second: moving a file without replacing another used `renameat2()`, which Android declares from Android 11; on Android 10 the same system call is made directly. An Android build of 0.16 also builds a second copy of its code generator for the PC that compiles it; the port never generates code, so a new option, `REXGLUE_SKIP_HOST_TOOL`, leaves it out.
- **Phase 1 done (December 28):** ReXGlue 0.16.1 compiles completely for Android ARM64 **at API 29 (Android 10)**, and all 91 game code files compile against it. Next: phase 2, the core (threads, memory, kernel, files, settings), carrying over the port's own changes to those parts (71 files, about 7,900 lines) and getting the upstream thread fixes.
- **Phase 2 started — threads and memory** (December 28). Compared with the port's own changes on 0.9:
  - Already in 0.16, nothing to carry over: waits on several objects now sleep until one of them changes instead of polling every millisecond (the port had written its own fix for this; 0.16 goes further and hands a signal straight to the thread waiting for it), Android's mutexes without the "robust" mode, the fallback for old kernels that ignore `MAP_FIXED_NOREPLACE` (Snapdragon 855 on Android 10/11), commits without reading `/proc/self/maps` each time, and passing faults that are not the game's on to Android's crash handler.
  - Carried over: guest thread priorities are not requested from Android (apps may not use real-time scheduling, so every request failed and logged a warning), and the **memfd fallback for the 4.5 GB guest memory** when Android refuses so large a shared-memory region, as a Samsung Android 17 build did ("Unable to reserve the 4gb guest address space"); `LIBERTY_FORCE_MEMFD=1` still skips straight to it.
  - Carried over: **guest spinlocks watch the lock word for a while before giving up the core** (64 rounds of 32 checks, as in the 0.9 port), instead of calling the scheduler on the first miss; and the per-thread yield and spin counts that the thermal log prints every 5 s (`yields/spins-5s=`), now declared in `rex/kernel/xboxkrnl/yield_stats.h`.
  - Not carried over: mapping guest thread priorities to Android "nice" values. It only ran with `ignore_thread_priorities` off, which no build used (0.16 keeps it on by default too), so behaviour is unchanged.
  - Carried over: **the streaming LZX decoder** that replaces GTA IV's own decompressor for game resources (`rex/filesystem/lzx_persistent.h`, unchanged), and the reviewed libmspack patch it needs (Xbox XMem raw blocks are not padded), now also registered for the 0.16 copy of libmspack and applied by the 0.16 workflow.
  - Already in 0.16: the guest `memcpy`/`memset` family takes a 32-bit size (the port had fixed a crash where the upper half of a 64-bit register reached `memset`).
  - Carried over, **file reads while GTA IV streams** (`kernel/object/file_object.cpp`): a read at an explicit offset on an asynchronous file no longer moves the file's shared position (0.16 moved it after every non-zero offset, so overlapping streaming requests corrupted each other's position); synchronous files follow every read, including one at offset 0; a scatter read at offset 0 reads from offset 0 instead of the current position, and stops at a short page; and the whole destination must be one writable heap range, for virtual memory too, so a bad guest pointer fails the read instead of crashing.
  - Already in 0.16: a read without an offset uses the current position (0.9 used offset 0), and the completion routine is queued before the event is set.
  - Left for phase 4 (diagnostics): the log lines sent to logcat, which the in-app reports read; quieter logging of GTA IV's optional cache-file probes.
- **Phase 2 status (December 28):** every core change of the port is decided (`docs/REXGLUE_UPGRADE.md`, "Phase 2 file by file"): the ones that keep the game running are in 0.16 already or carried over and building; save/profile folders, data-file mods and achievements move to phase 5 with the app, because they depend on where the app points 0.16; the online/LAN multiplayer work waits until the game runs. Next: phase 3, the `gta4_native` renderer as a 0.16 graphics driver.
- **Phase 3 started — the renderer** (December 28). Design in `docs/REXGLUE_UPGRADE.md`: `gta4_native` becomes a 0.16 graphics driver module, keeping its own copy of the port's tuned 0.9 Vulkan host (presenter, device, queues) instead of 0.16's. First step: the renderer (318 files) and the 122 headers of the 0.9 SDK it uses are copied into `glue/rexglue-0.16/src/gpu/gta4_native`, the headers under a private `rex09/` include root and `rex09::` namespace so they cannot collide with 0.16; a new option `REXGLUE_GTA4_NATIVE` builds it, and a third workflow job, **gta4-native**, compiles it and lists every error (allowed to fail while the port is in progress).
- **The renderer compiles** against its `rex09` headers (all 17 sources, checked locally; the gta4-native job checks it for Android). What it still needs from outside is listed in `docs/rexglue-upgrade/gta4-native-unresolved.txt` (about 130 symbols): the pure 0.9 parts (texture conversion and info, the Vulkan host: provider, submission tracker, presenter, util; the port's diagnostics) are copied next, and the parts bound to the runtime (settings, clock, folders, guest memory, the app window) get adapters to 0.16.
- **The renderer's own dependencies are complete** (December 28): the pure parts of the port's 0.9 SDK it links against are copied next to it, renamed to `rex09` (Xenos and texture tables and conversion, the whole tuned Vulkan host: instance, device, provider, submission tracker, presenter with its FSR/CAS output shaders, immediate drawer, upload pools, samplers, RenderDoc hook; memory swap helpers, dynamic library loading; the GPU flight recorder and transition diagnostics), plus the renderer's DLSS stubs, options and shader options. What is left to connect is only what belongs to the running engine (24 symbols: settings, logging, clock, folders, guest memory lookup, thread names, the app window) and the game's shader cache tables — the adapters to 0.16 are next (`docs/rexglue-upgrade/gta4-native-unresolved.txt`).
- **Adapters done — every 0.9 symbol of the renderer is now resolved** (December 28). The renderer side and 0.16 meet only through `compat09/bridge016.h`, plain functions with no SDK types, so neither side ever includes the other's headers. Logging: the renderer's 0.9 loggers write to logcat under the `LibertyRecomp` tag, as before (the in-app reports keep reading them), and to the 0.16 log. Time, folders and thread names: the same platform calls the 0.9 POSIX code made. Guest memory: the renderer's `TranslateVirtual`/`TranslatePhysical` go through the bridge, filled in when the title attaches. Settings: the renderer keeps the 0.9 settings registry for its own options. The presenter/window attachment is a placeholder until the driver module exists. Left at link time: 0.16's logging internals (link `rex::base`), the game's shader cache tables and smolv/xxHash/zstd.
- **The renderer is now a 0.16 graphics driver** (December 28). New library `librexgpu-xenos-gta4-native.so`: the module `rexgpu-xenos-gta4-native` registers the driver **"gta4-native"** of the Xenos family, which is what 0.16 loads when the game selects that GPU driver. How it fits together:
  - **Window:** 0.16 hands the driver the phone's window (`ANativeWindow`); the driver passes it to the renderer, whose tuned 0.9 Vulkan presenter makes its surface from it exactly as on 0.9. The renderer holds its own reference to the window, so going to the background or locking the screen cannot leave it pointing at a destroyed window (the 0.9 black-screen-after-unlock fix is kept).
  - **Presenting:** 0.16's present thread takes the place of the old UI thread. It sleeps until the presenter asks for a frame (immediately or at a paced time) and only then paints and presents, so it does not wake up for nothing between frames.
  - **Game commands:** the game's hooks reach the renderer through exported functions (`liberty_gta4_native_*`: command ABI, submit, execute, shader storage, guest memory), the same calls they made on 0.9. Guest memory is read through translation functions the game sets from its 0.16 address space.
  - **Xenos calls** (ring buffer, registers) are answered without emulating anything, as on 0.9: the game's own GPU command stream is not executed, its hooks drive the renderer.
  - The renderer no longer needs the 0.9 memory system: it reads guest memory through a small view on the bridge.
- **The game's shader tables are built into the driver:** the recompiled shader cache and the hash-specific shader overrides (compiled from HLSL with DXC at build time, as on 0.9), plus zstd, smol-v and xxHash. The library links with `--no-undefined`, so any missing piece fails the build instead of the game at startup. The gta4-native workflow job now builds and links the whole driver: **it links on Android** with nothing missing (about 120 MB before stripping, most of it the shader tables, as on 0.9), and the five entry points for the game's hooks are exported.
- **Phase 4 started — audio, controls and logs on 0.16** (December 28). Each of the port's 0.9 changes was compared with 0.16's new audio, input and window code (table in `docs/REXGLUE_UPGRADE.md`). Carried over:
  - **Audio:** the Android queue depth of 32 frames (16 stuttered on phones, 64 lagged); the adaptive refill after a dropout (waits for a few frames before playing again, so one hitch does not turn into crackling); AAudio's normal buffering unless low-latency mode is chosen; both audio threads at Android's audio priority, so the render threads cannot starve them. 0.16 already had the rest (silent fallback, stereo reopen, safe client removal, and the XMA decoder fixes for loops, split frame headers and decoding only kicked voices).
  - **Touch:** 0.16 did not pass finger touches on at all (SDL turned them into mouse clicks). Now every finger reaches the game as its own touch point, in screen pixels with pressure and time, only from the screen itself, and SDL's touch↔mouse conversion is off. This is what the port's on-screen controls need.
  - **Controller:** stick sensitivity, response curve, trigger deadzone, axis inversion and vibration strength from the port's controller settings; the vertical stick axes now read 0 when centered (0.16 read -1).
  - **Logs:** the 0.16 log goes to logcat under the `LibertyRecomp` tag, as the port's logs always did; the renderer's lines appear once, in their 0.9 format; expected misses on the game's cache partitions no longer log a warning each time.
  - Game-side pieces (Thermal Guard, performance hint, thread pinning, the touch overlay) and the mapping of the launcher's settings to 0.16 are phase 5.
- **Phase 5 started — the game on 0.16** (December 28). Plan in `docs/REXGLUE_UPGRADE.md`. First step: a new project, `glue/gta4-recomp-016`, builds the game the way 0.16 projects are built (the SDK added as a subproject): the recompiled code generated by the 0.9 tools is copied into the build folder and adapted to 0.16, and the app (`libmain.so` on Android, the library SDL's activity starts) launches it as a 0.16 title with the port's renderer selected as the graphics driver. The game's own hooks (about 50,000 lines) move onto it next, area by area, through a small compatibility layer for the 0.9 calls they make. A fourth workflow job, **gta4-app**, builds `libmain.so` and lists every compile and link error.
- **The game's code compiles on 0.16 and almost links** (December 28): every recompiled file built for Android; the link listed only ten missing names. Nine were the game's fast C-library replacements (`memcpy`, `strstr`, …), which 0.16 renamed from `rexcrt_*` to `rexshim_*` — the adapter now maps the old names. The tenth was a crash guard of the port's, which is now the first game hook moved to 0.16: the **stale-object guard** (the fix for the crashes where the game frees an object on one thread while another still reads it) checks guest memory through 0.16's address space and logs the same `stale-object-guard` lines. The game's own settings start a 0.16 settings group of their own (`gta4.*`), beginning with this guard's switch. Result: **the game's `libmain.so` links on Android** against 0.16 with nothing missing (42 MB).
- **One settings store for the game and the renderer, and `native.toml` as before** (December 28).
  - New shared library `liberty-runtime09`: the port's settings registry, log categories, clock, folders and thread names now live in one place, used by both the renderer driver and the game. A setting the launcher changes is seen by both, and both log under the same `LibertyRecomp` tag.
  - The game app is named `LibertyRecomp` again, so 0.16 keeps its files in the same folder as before (`Android/data/<package>/files/LibertyRecomp`). It loads `native.toml` from there at start, before anything runs.
  - The launcher's names for audio and controller options (`audio_maxqframes`, `audio_low_latency`, `gamepad_left_sensitivity`, `gamepad_rumble_strength`, …) still load, save and change as before. Their values are passed on to 0.16's audio and input, at start and whenever they change.
  - The game reaches the renderer through the same five entry points its hooks used (command ABI, submit, execute, shader storage). When the game starts, it hands the renderer its memory before any game code runs.
- **The renderer hooks are on 0.16** (December 28). These are the game hooks that tell the renderer what to draw, without which nothing appears on screen (`gta4_native_hooks.cpp`, about 7,700 lines). They are now part of the 0.16 game, together with the hooks they rely on: screen aspect and HUD layout, presentation and frame boundaries, presentation options, font selection, and the anti-aliasing and HDR controllers.
  - The code is copied unchanged by a new tool (`tools/rexglue016/port_game_source.py`), which applies the same renaming the renderer got. The hooks still ask for "the runtime" as they did on 0.9; a small stand-in answers with 0.16 equivalents: the game's memory, the renderer, the window size and the app folder.
  - The game's own settings (draw distance, shadows, reflections, frame limit, aspect ratio, HDR, …) keep their exact names, defaults and ranges, so `native.toml` and the launcher read them as before.
  - Also moved: the **in-game menu extension** (Display/Advanced Graphics pages, sliders, options), and the **Android power code**: Thermal Guard, the performance hint, GPU clock watch, hot-thread pinning and the frame-wait hook. Their threads start when the game library loads, as before.
  - Areas these hooks touch that come later: the touch controls (help text, weapon HUD, radar, layout editor), quick save text, the 64-player multiplayer layer and Sony controller extras. Until then a clearly marked stand-in does what the game does without them (the game's own behaviour).
  - The port's log calls keep their 0.9 format next to 0.16's: in the game they are named `REX09LOG_*`, so the two logging systems never clash.
- **The 0.9 start-up steps run on 0.16** (December 28). What the old app did before and after the game started now happens in the 0.16 app, in the same order:
  - Launch options from the launcher (`--game_data_root`, `--user_data_root`, `--cache_root`, … and any setting as `--name=value`) are read again, and `native.toml` loads from the same folder.
  - The 0.9 folder layout is kept: the game in `LibertyRecomp/game`, the update in `game/update`, saves in `LibertyRecomp/saves`, the shader cache in `LibertyRecomp/shader_cache`. 0.16 is pointed at those folders, so nothing has to be moved or installed again.
  - Before the renderer starts: safe mode (`gta4_safe_mode`), then the presentation mode, upscaler, frame generation, anti-aliasing and HDR are checked against each other and fixed up exactly as on 0.9 (moved unchanged into `gta4_startup.cpp`).
  - After the game starts: the Android services (GPU turbo, the thermal log, hot-thread pinning and the live settings watcher that applies changes from the launcher while you play), the presentation options, the anti-aliasing controller and the in-game menu's save path to `native.toml`.
  - ReXGlue 0.16 now exports its yield counter (`TakeYieldCountSummary`), which the thermal log reads.
- **Touch controls on 0.16** (December 28). The whole 0.9 touch layer moved over: the on-screen buttons and sticks, the context buttons (enter car, weapons, phone, radar), the layout and its settings file (`touch-controls.ini`), the custom icons (`touch-icons`), the camera and help-text hooks.
  - Drawing: 0.16 builds the ImGui frame and hands it to the renderer; the renderer now draws it with the port's presenter, the way the 0.9 app's ImGui drawer did (`overlay09.cpp`: font atlas updates, icon textures, clip rectangles). Before, 0.16's overlays were not drawn at all.
  - Fingers: 0.16's touch events (device, finger, position, pressure, time), focus and resize feed the port's pointer service again (`touch_input016.cpp`), with the picture placement read from the renderer so touches line up with the game.
  - Pad: the touch controls' pad is merged into the controller the game reads (buttons combined, the stronger trigger, the stick pushed further), as on 0.9, through a small hook added to 0.16's input system (`rex/hid/virtual_pad.h`). Without a controller the phone vibrates, and stops when a controller takes over.
  - The touch overlay never takes input away from the game, and touches are ignored while a full-screen 0.16 dialog is open.
- **More of the game on 0.16** (December 28):
  - Controller and touch input hooks (`gta4_input_hooks`): action replay, vehicle weapons, aiming and camera. The last pad state they compare against now comes from 0.16's input system (a small `TryGetLastPadReading` hook). The separate PC keyboard/mouse sampling of 0.9 is gone on 0.16 (0.16 maps keyboard and mouse onto the pad).
  - City streaming hooks and their diagnostics, population, cutscene/transition hooks, the loading-screen parallax fix, legal-screen trace, audio lifetime trace and the ramped audio mix.
  - The LZX decoder hooks, on the port's persistent decoder (built into the app with libmspack).
  - Motion hooks: the native-function thunks they need now come from 0.16 (`TitleRuntime::AllocateThunk`). Controller tilt stays off: 0.16 reads no controller motion sensors yet (the phone gyro still works through the launcher).
  - The launcher's JNI bridge (`android_platform_stubs.cpp`): settings from the launcher, touch layout and editor, viewport, gyro samples, cheats (queued once quick save moves), host menu pause.
  - FSR 1 and CAS are enabled again in the renderer's presenter. They were left out of the 0.16 renderer build, which only had bilinear scaling.
  - The touch sources were missing from the app's build list in the previous commit, so that build failed to link; fixed.
  - Still to port: quick save, the controller button prompts (they need 0.16's file system), DLC folders and data mods.
- **Quick save, button prompts, episodes, mods and speed settings on 0.16** (December 28):
  - Quick save is back, with the launcher's cheats and the optional local achievement awards while cheating (`gta4_cheat_achievements`), now unlocked through 0.16's achievement manager. Native function lookups and thunks come from 0.16's title runtime.
  - Controller button prompts: the patched `xbox360.rpf` with the icons of the connected controller is built as before and laid over the game's files with a 0.16 file-system overlay, before the game starts.
  - Episodes (TLAD/TBOGT): 0.16 now reads marketplace packages from the same flat folder as 0.9, `<install>/dlc/<package>`, through a new 0.16 setting (`kernel.marketplace_root`). Installed episodes are found without moving anything.
  - Loose data mods (`data_file_mods`, `<install>/mods`): the same checks and order as 0.9. Each mod is laid over `game:` / `update:`, and the report file and status are written for the launcher.
  - Speed: the game build gets the 0.9 Android settings again: fused vmaddfp/vnmsubfp (as the console rounds), no float contraction beyond the generated code, 16 KB pages, direct calls between recompiled functions, the hot-function order file, ThinLTO and optional PGO. 0.16 compiled its own code with strict floating point, which blocks vectorizing the renderer's float math; on Android it now uses the 0.9 setting (contraction off).
  - Build fixes for the NDK: the 0.9 and 0.16 headers both carried libc++'s missing `clock_cast` backport and both defined `REX_ASSERT`; now one definition wins (three hook files failed to compile).
  - Link fixes: the transition recorder and PNG decoding now live in the shared runtime (one copy for the renderer and the game), the thread id helper was added there, and the 0.9 audio handoff trace (a diagnostic 0.16's audio has no recorder for) is a stand-in that stays off.
  - The launcher's game installer (`liberty_install`) still uses the 0.9 file system code; it will be built on its own (with its own hidden copy of that code) when the 0.16 APK is packaged.
- **APK build for ReXGlue 0.16** (December 28): a new workflow, `build-android-apk-016.yml`, builds the signed APK from this branch (push it to `apk-016`, or run it from the Actions tab once it is on main):
  - The 0.16 game with ThinLTO and the same CPU choices as the 0.9 APK (generic or armv8.2).
  - The installer (`liberty_install`) built from the 0.9 tree as before, the GPU driver proxy and the pinned drivers.
  - Signed with the same key, so it installs over the current app.
  - `package_release.py --engine 016` stages every library the 0.16 build made (0.16 loads its modules by name), the installer with its 0.9 runtime, and 0.16's SDL Java classes, and checks every library's dependencies are inside the APK.
- **First 0.16 APK build: packaging fix** (December 28). The game built with ThinLTO; packaging stopped because the 0.16 SDK writes its libraries (modules, SDL3, the renderer driver, the shared runtime) to `glue/rexglue-0.16/out/<platform>`, not to the game's build folder, so only `libmain.so` was found. The script now collects both.
- **First ReXGlue 0.16 APK built** (December 29): `Liberty4Ever-v1.4-rexglue016-generic.apk` (run 52409582000; the first attempt hung while fetching dependencies and was re-run). It holds the 0.16 game and SDK libraries, the 0.9 installer, the driver proxy and the pinned drivers. Waiting for the phone test.
  - The 0.16 SDK turns its Tracy profiler on by default (on demand), so this first APK carries `libTracyClient.so` and the profiler checks. The next 0.16 APK turns it off (`REXGLUE_ENABLE_TRACY=OFF`), as the 0.9 releases did.
- **First 0.16 phone test: the game stops right after loading** (December 29). The launcher menu works. Starting the game ends with SIGABRT on a native thread about 7 ms after `libmain.so` loads, before the game's main function runs. Android gave no tombstone and no abort message, so the cause can't be seen yet.
  - New: a native crash logger in libmain (`crash_logger016.cpp`). It writes the signal, the thread and a backtrace (library + offset + nearest symbol) to logcat under `LibertyCrash`, and logs uncaught C++ exceptions with their message, then hands the crash to Android as before. The launcher's debug log captures it, so the next report shows where the abort comes from.
- **Confirmed on the phone, December 29 (run 52546836707):** the top minimap sits at the right height again, the Graphics presets list opens, settings persist across restarts, the game exits without a crash, and the log has no "unknown option" lines. FSR 1 Quality held the 30 FPS limit (short session).
- **Top minimap sat almost against the top edge on 0.16** (user report, December 29). The touch HUD places the top-left minimap from the window's safe area (`gta4_touch_radar_top`, with `gta4_touch_radar_margin` -0.06 measured from the top of that area). On 0.9 the safe area came from SDL (`SDL_GetWindowSafeArea`), which leaves out the display cutout and Android's system-gesture edges; on a landscape S24 Ultra that keeps about 79 px at the top even with the bars hidden. The 0.16 touch code passed the whole window instead, so the minimap moved up by that much. `touch_input016.cpp` now reads SDL's safe area again, scaled to the window's pixels, and falls back to the whole window only when SDL has none. The help text placement uses the same safe area. This is not a widescreen problem: the HUD's aspect correction (`gta4_aspect_policy.h`) was already active.
- **0.16 test, December 29: settings are kept, no crash on exit.** The report shows `native.toml` loaded from the launcher's folder, the game folder and update folder found, FSR 1 applied as configured (the two earlier 0.16 runs used native 1280×590 because the settings never arrived), six minutes of play, and a clean exit (title terminate, then Android closing the task; no crash report).
  - The log still listed 53 launcher options as "unknown option". They were applied: the settings bridge reads them as 0.9 settings, then 0.16's own command-line parser checked them against its registry and warned. The SDK gets `rex::app::SetForeignOptionFilter()` (app.h, command_line.cpp; command_line.cpp includes app.h so librexapp exports it, the first build failed to link without it), and the bridge registers the 0.9 setting names with it, so the parser skips them quietly. Four 0.9 SDK options have no 0.16 setting (`diagnostics`, `diagnostics_categories`, `log_max_file_size_mb`, `log_max_files`); they are skipped quietly too.
  - Checked against the last 0.9 report and left as is: the `cache:`/`cache1:` probes (0.9 also left them unmounted, the game falls back) and the missing `game:\xbox360\audio\config\*` files (0.9 failed on them too; the game reads them from the RPF).
- **0.16 runs on the phone; settings were not kept** (December 29, two test reports). The game played for six minutes in each run (an achievement unlocked). Two problems showed:
  - Settings changed in the launcher or in the game were gone on the next launch. 0.16 keeps its files in `<HOME>/.config/LibertyRecomp` on Android, so the game read and wrote `native.toml` there. The launcher keeps it in `<XDG_DATA_HOME>/LibertyRecomp` (its data folder), as 0.9 did. The game now uses the launcher's folder for `native.toml`, saves, the shader cache and the touch layout.
  - The launcher's options (`--name=value`) never reached the 0.9 settings: 0.16 gives the app only the positional arguments through `GetArgs()`. The settings bridge now reads the whole command line (`GetCommandLine().GetAll()`). The game folder still worked because 0.16 itself knows `--game_data_root`.
  - The renderer crashed (address 0x10) when the game exited. The APK build now prints the function names for crash offsets listed in `tools/rexglue016/symbolize.txt`. That showed the cause: the renderer keeps draw-state snapshots in its own memory pool, and a held frontbuffer resolve (`deferred_frontbuffer_resolve_`) still pointed into that pool after it was freed, because the pool is destroyed first. The renderer's `Shutdown()` now releases that resolve and the last pipeline and shader snapshots while the pool still exists.
- **Found the 0.16 start-up abort** (December 29, from the crash logger's backtrace). The power-hint thread, started when libmain loads, freed a block through ReXGlue 0.16's allocator (`rex::memory::detail::DeleteBlock`). The block had been allocated with libc++'s own malloc, so the allocator stopped the game ("foreign pointer").
  - Cause: 0.16 sends every `operator new`/`delete` to one allocator, exported by libmain and each SDK library. Android binds a library to those exports only when it loads in the same group as libmain. SDL's activity loaded `libSDL3.so` on its own first, which also loaded `libc++_shared.so` outside that group, so libc++ kept its own malloc. Memory then crossed between allocators, for example strings grown inside libc++ and freed by inline code in libmain.
  - Fix: the activity now loads only `libmain.so`, so SDL3, libc++ and every ReXGlue library load as its dependencies and share the 0.16 allocator. libmain's new `JNI_OnLoad` runs SDL3's (SDL's Java natives and the Java VM) and the 0.16 base library's.
- **Launcher: the Graphics presets list did not open** (reported on the 0.16 test; the launcher code is the same as before). Picking "Graphics presets" first reads the GPU name through a temporary EGL context, only to mark one preset as "Recommended". That lookup can no longer stop the list from opening: if it fails, the list opens with the RAM-based recommendation, and the failure is written to the debug log.
- **Multiplayer is skipped for the first 0.16 build.** The game runs offline; multiplayer comes back later as an update to the same app.
- **Fixes found on the way:**
  - The last build failed to link (three Android performance settings were defined twice); fixed.
  - Four files tested for Android without including the platform header, so their Android paths could be compiled out (for example the smaller Android audio queue default); fixed.
- No phone tests are needed until the new build runs; then one test with a 10-minute report.

**Thermal Guard acts when the phone limits the GPU** (December 28, 2026)

- **What the tests showed:** on the Galaxy S24 Ultra, Samsung caps the GPU at its lowest level (1000 → 366 MHz) and the big CPU cores at about 1.5–1.8 GHz within **about 1.5 minutes**, with the GPU at only 56–59 °C, while Android still reports no or light thermal status. The frame rate then falls from 30 to about 20 FPS. Thermal Guard only reacted to Android's "severe" status or a 10-second forecast of 95 %, which never came in a 10-minute session, so it never lowered anything.
- Thermal Guard now also reads the GPU clock ceiling the phone allows (Adreno, `/sys/class/kgsl/kgsl-3d0/max_gpuclk`). When the ceiling stays below **60 %** of the highest one seen in the session for two readings in a row (about 4 seconds), it counts as hot: the draw distance is lowered (to 70 % of the current value, not below 0.5) and GPU Turbo backs off. They return once the ceiling is back up and the phone has stayed cool for 10 seconds. Less distant detail means less work for both the GPU and the main thread, which runs close to its 33 ms budget once the CPU is capped.
- The log shows when the phone caps or releases the GPU (`thermal-guard: GPU clock ceiling …`).
- New setting `android_thermal_guard_clock_ratio` (default 0.6; 0 turns this check off). Mali and Xclipse GPUs have no such file and keep the previous behaviour.

**Compatibility mode no longer changes your saved settings** (December 28, 2026)

- **Bug found:** Compatibility mode (`gta4_safe_mode`) turns off 63 optional features for one run, including **Android performance hints**, **Longer texture reuse** and **Thermal Guard**. When any setting was saved while it was on, those forced values were written to `native.toml` too, so they stayed after the mode was turned off. Every test from December 22 to 28 ran with Compatibility mode on (Thermal Guard never ran), and after turning it off Android performance hints and Longer texture reuse were still off.
- Values forced by Compatibility mode are now **for that run only**: saving a setting keeps the player's own value, or leaves it out when it was never set (new `SetLaunchOnlyFlag` in the cvar system, with a regression test).
- Settings already changed this way are not reset automatically. Check **Android performance hints** (should be on) and **Longer texture reuse** in Settings › Performance.
- Measured the same day with both turned back on: average **25.5 FPS** instead of 23.6, windows under 20 FPS down from 37 % to 24 %.

**Compatibility mode notice in the launcher** (December 28, 2026)

- When Compatibility mode is on, the launcher shows a notice under the title: speed shortcuts, performance hints and Thermal Guard are off. Tapping it opens Settings.
- The setting's description now says the same and that it is for troubleshooting only.

**New shader pack** (December 26, 2026)

- **Cause found:** the December 22 diagnostics showed that the shader code the game generates is **the same with Turnip 27.0.0-R4, 26.3.0-R6 and Vauzi v4.3**, but the old pack had been learned with an older build of the app (the v1.3 days), whose shader code no longer matched. That is why the game dropped every effect in it, even on the driver it was recorded with.
- The bundled pack (`pipeline-seed.recipes`) is rebuilt from effects learned with current builds on the three Turnip drivers: **1012 recipes** (309 from R4, 318 from R6, 385 from v4.3), Low and High variants included. Each source file was checked (format, record size, count and checksum) before merging. Recipes stay tied to the shader code, not to the driver.
- The old pack had 412 recipes, all from the old build.
- If learned or bundled effects stop matching the shader code again, the log now prints a warning saying how many and that the pack needs to be rebuilt with the new build.

**Thermal Guard on every preset** (December 25, 2026)

- **All four presets** (Low, Medium, High and Ultra) now turn **Thermal Guard** on. Before, only Low and Medium did. This stays until heat improves; it can still be turned off by hand in Performance. In a December 25 test on a Galaxy S24 Ultra, High at 30 FPS without it went from 46 °C to **64.7 °C in one minute**, and within two minutes Android held the GPU at about a third of its clock and the CPU at 2.0 GHz, for an average of 26.6 FPS. Thermal Guard lowers the draw distance a little when heat builds up, before Android cuts the GPU on its own.

**Shader pack diagnostics** (December 22, 2026)

- On the first session with Turnip 27.0.0-R4, the bundled pack loaded its 397 effects but prepared **none**: they all left the list without compiling, and the game then compiled 126 effects during play (12.7 s of stutter). The second session, with the effects that the first one learned, compiled only 2. The preparation line in the log now says how many recipes were dropped because the GPU lacks a feature and how many because the shader code no longer matches (with the first example), so the next report shows the cause before the pack is fixed.

### Planned

- **Fewer shader-compile stutters**: more compile threads and a larger shader pack with the High-preset variants.
- **Android performance hints** and less CPU/GPU work per frame.
- **Model detail distance, live test**: confirm in game that changing it while playing switches models at once.
- **Fewer draw calls**: scene geometry still costs about 4 ms per frame even on Low, so the next big gains are in how the renderer submits objects.
- **Mali support**: fixes based on reports from testers with Mali GPUs.

---

## v1.4 — December 19, 2026

### Added
- **Version numbers everywhere**: the APKs are now named `Liberty4Ever-v1.4-armv8.2.apk` and `Liberty4Ever-v1.4-generic.apk`, and the launcher and reports show **v1.4**.
- **Shader pack**: the app now ships a list of **412 graphics effects** already learned while playing. On first launch the game prepares them before gameplay, so they don't stutter the first time they appear. Effects that aren't in the pack are still learned while you play and prepared on the next launch.
- **Restart button**: after changing a setting that needs a restart during gameplay, the dialog now offers **Restart** and **Later**. *Restart* reopens the game straight away, with the same logging mode, and applies the new settings. In the launcher, settings simply apply on the next *Play*.
- **Sun shadows every 2 or 3 frames**: new options in *Settings → Graphics → Sun shadows*. Redrawing them every 2 frames costs about half as much as every frame; shadows of fast-moving cars can trail slightly.

### Changed
- **Presets use the new shadow options**: Low = off, Medium = every 3 frames, High = every 2 frames, Ultra = every frame.
- **Model detail distance** now sits right below **Draw distance** in *Settings → Performance*.
- **Graphics preparation time** at startup now defaults to **10 seconds** (was 3), so the shader pack can finish on first launch. When everything is already prepared it still takes under a second.

### Upgrading
- v1.4 installs over v1.0–v1.3 without losing saves or settings.

---

## v1.3 — December 18, 2026

### Changed
- **Lighter shadows in the High preset** (256 map size, 1.0 distance). Ultra now uses 512 / 1.5 instead of 1024 / 2.0.

### Measured on a Galaxy S24 Ultra (30 FPS, cold start)
| | Low | High |
|---|---|---|
| GPU time per frame | **8.6 ms** | 16.8 ms |
| Max GPU temperature | **55 °C** | 61 °C |
| Texture memory | **198 MB** | 793 MB |

---

## v1.2 — December 17, 2026

### Added
- **Model detail distance**: controls how far away buildings, cars and props switch to simpler models. Lower values reduce GPU work and heat. It can be changed during gameplay.
- **Texture memory limit**: optional cap for texture memory (Auto, 256 MB up to 1536 MB).

### Improved
- **Phones with 6 GB of RAM or less**: textures are now kept to about a tenth of the RAM (about 370 MB on a 4 GB phone, 570 MB on a 6 GB phone). This prevents Android from closing the game for lack of memory.
- The presets now also set model detail distance and texture memory.

### Measured on a Galaxy S24 Ultra
- With the **Low** preset, the phone **never throttled** in a 6-minute session (max 51 °C) and used **93 MB** of texture memory, compared with 709 MB on High.

---

## v1.1 — December 17, 2026

### Added
- **Graphics presets** (*Settings → Video → Graphics presets*):
  - **Low**: entry-level phones (4 GB RAM, Adreno 610, Mali-G57)
  - **Medium**: mid-range phones
  - **High**: recent high-end phones
  - **Ultra**: maximum detail, short sessions
- **Recommended preset**: the launcher checks the phone's RAM and GPU and marks the best preset.
- **New visible settings**: traffic, pedestrian and parked car density, shadow cascades and streaming memory budget.

### Note
- The previous builds used **125%** traffic and pedestrian density, more than the original console game, which added CPU load. It can now be adjusted, and 100% matches the console.

---

## v1.0 — December 15, 2026 — First Liberty4Ever release

### Fixed
- **Crash when driving in the first mission.** The game's memory and text functions (memset, memcpy, string copies) read sizes as 64-bit numbers instead of the console's 32-bit ones, which caused random crashes. Confirmed on Samsung, Motorola and Xiaomi phones.
- **Game folder detection**: the game now uses the folder chosen in the launcher (for example Android/media) instead of always looking in Android/data.

### Added
- **Thermal Guard**: when the phone gets hot, it lowers the frame limit to 30 FPS and then the draw distance, before overheating causes stutters. Your own settings come back when the phone cools down, and they're never overwritten.
- **Optimized builds (PGO + armv8.2)**, measured on a Galaxy S24 Ultra:
  - CPU load: **63% → 53%**
  - Average GPU temperature: **56.7 °C → 54.0 °C**
  - Time until the phone starts throttling: **6.8 → 8.8 minutes**
- **Crash capture** (based on XHYN's Test13 work): if the game closes unexpectedly, a crash report is saved and included in *Share report*.
- **CPU load** in the performance log, to measure future optimizations.
- The launcher's links now point to Liberty4Ever. All original credits are kept.

---

## 🙏 Credits

- **vaduur**: original LibertyRecompAndroid port
- **XHYN**: XHYN IV (r2 series), the base of Liberty4Ever
- **OZORDI**: LibertyRecomp
- **ReXGlue SDK** and **Xenia**: the static recompilation and Xbox 360 research that make this possible
- Everyone who tests builds and sends reports ❤️

*Liberty4Ever is a fan project and is not affiliated with Rockstar Games or Take-Two Interactive.*
