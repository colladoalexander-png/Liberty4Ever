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

## Phases

1. **Base** — vendor 0.16.1, build it for Android ARM64 on GitHub (`.github/workflows/rexglue-016.yml`), keep Android 10 (API 29) if the SDK allows it, and add the compatibility layer for the generated code.
2. **Core** — threads, memory, kernel, files and settings; the port's kernel/XAM changes; the upstream thread fixes come in here.
3. **Renderer** — `gta4_native` on the 0.16 GPU layer (the largest phase).
4. **Audio, controls, power** — audio, touch/gamepad/mouse, ADPF and Thermal Guard, diagnostics.
5. **App** — `gta4-recomp` on the 0.16 module system, the Android launcher, then one test on a phone with a 10-minute report.

Each phase must compile on GitHub before the next starts. The phone test happens once, at the end.
