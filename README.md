# KPad iOS Glass

Hardcoded, low-overhead iOS 27 Liquid Glass Zygisk / HyOS module for **Redmi K Pad 2 (`yili`)** running HyperOS 4 (`OS4.0.4.0.XAKCNXM`, Android 17 API 37, MTK `MT6993`/`MT8910`, SukiSU Ultra + NyaZygisk v2.5).

Based on [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass) (Apache-2.0) and [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio) glass materials, tuned for crystal-clear translucency, crisp 45° diagonal white specular rim highlights, and readable Control Center tiles without WebUI, SHM, or companion overhead.

## Architecture & Visual Tuning

- **Minimal process scope** ([`src/glass_config.h`](src/glass_config.h)):
  - **HWUI (`libhwui.so`)**: `com.android.systemui` (Control Center, Notification Shade, Lockscreen Notifications, Lockscreen Glass Clock) and `com.miui.aod`.
  - **HyOS Impeller/Vulkan (`libhyper_os_flutter.so`)**: `com.miui.home` (Desktop Dock, Floating Dock, folders, widgets) — skips HWUI scanning inside the launcher.
  - All other processes immediately `DLCLOSE_MODULE_LIBRARY` (zero overhead in apps and games).
- **Zero-screenshot native shader pipeline** ([`src/demo_material_shader.h`](src/demo_material_shader.h), [`src/shaders/hyos_glass.frag`](src/shaders/hyos_glass.frag)):
  - **iOS 26 Liquid Glass alignment**: clean restrained chroma (`saturation = 1.08–1.18`), `0.68f` shade backdrop blur scale, luminous 3D Fresnel bevel glow on Lockscreen Clock / Notifications / Buttons, and `0.95–1.25dp` crisp specular rim highlights.
  - **Low-overhead shader & mipmap budget**: dead completion branches (`ring` / `key` / `highlightMask`) stripped from HWUI SkSL and HyOS SPIR-V; 3-level mipmap pyramids (`4.0f` HWUI / `3.5f` HyOS LOD cap) and tightened `24dp` shared atlas guard band.
  - **Edge-safe backdrop sampling** ([`src/demo_renderer.cpp`](src/demo_renderer.cpp)): uses `kClamp` (`SkTileMode::kClamp`) for the atlas guard band so tiles near screen edges never sample transparent-black borders.
  - **Readable Control Center**: `RegularMedium` panels use clear tinted glass (`faceFrost = 0.12f`) with `luminanceRollOff` (`0.22`/`0.28`) and `applyMiGlassColor` preservation for inactive tile darkening and active toggles/sliders.
- **Platform & NyaZygisk fixes**:
  - MTK `libhwui.so` `onMakeBackground` owner chain fix (upstream Issue #4) with single-target `yili` profile ([`src/demo_hwui_profiles.inc`](src/demo_hwui_profiles.inc)).
  - `-femulated-tls` and `ThreadSlot` (`pthread_key_t` in [`src/thread_slot.h`](src/thread_slot.h)) to avoid `PT_TLS` / `TLSDESC` / `__cxa_thread_atexit` faults when `soinfo` is hidden under NyaZygisk `/memfd:zygisk-module`.
  - `3072 * 1024` shared backdrop atlas budget for `3008x1880` screens, 16 KiB ELF `PT_LOAD` alignment, and ARM64 BTI/PAC (`-mbranch-protection=standard`).

## Performance (`yili`, `Mali-G1-Ultra MC12`, 120 Hz)

Measured via `dumpsys gfxinfo` (`com.android.systemui`):
- Steady-state (6,676 frames): P50 frame **5 ms**, P90 **11 ms**; GPU P50 **3 ms**, P90 **7 ms**; **1.03%** jank.
- Post-optimization boot check (413 frames): GPU P90 **8 ms**, P99 **9 ms**, 0 shader errors.
- HyOS SPIR-V (`hyos_glass_modern` / `hyos_glass_legacy`): **5** `OpImageSampleExplicitLod` + **1** `OpImageGather` (~14–16% smaller than initial baseline).

## Build & Install

Requirements: Android NDK (tested with `30.0.16248370`), Python 3, CMake >= 3.22, Ninja (`.venv` or `PATH`).

```powershell
# Build + verify ELF safety + package dist\kpad-ios-glass-v0.1.0.zip
.\tools\build.ps1

# Clean rebuild, install via ksud, and reboot
.\tools\build.ps1 -Clean -Install -Reboot

# Install existing package, reboot, and verify SHA256 + process stability
.\tools\install.ps1 -Reboot -Verify
```

## Diagnostics

```sh
adb shell setprop persist.kpadglass.debug 1
adb logcat -s KPadIosGlass
adb shell setprop persist.kpadglass.debug 0
```

## License & Credits

- Licensed under [Apache License 2.0](LICENSE) (third-party notices in [`licenses/`](licenses/)).
- Based on [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass) and [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio).
