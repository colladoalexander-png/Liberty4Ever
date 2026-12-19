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

- **`armv8.2-pgo`**: optimized for recent phones (Snapdragon 855 / Exynos 9820 / Dimensity 1000 and newer).
- **`generic-pgo`**: works on any 64-bit phone. **Use this one on entry-level phones.**

---

## 🔜 v1.4 — In progress

- **Sun shadows every 2 or 3 frames**: new options that roughly halve the cost of sun shadows. Medium will use every 3 frames and High every 2.
- **Model detail distance** moves next to Draw distance, where it's easier to find.
- **Version numbers** in the APK file name, the launcher and the reports.
- **Shader pack (planned)**: a list of known effects bundled in the app, so graphics are prepared before playing instead of stuttering the first time they appear.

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
