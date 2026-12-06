# KPad iOS Glass

Hardcoded, low-overhead iOS 27 Liquid Glass Zygisk / HyOS module for **Redmi K Pad 2 (`yili`)** running HyperOS 4 (`OS4.0.4.0.XAKCNXM`, Android 17 API 37, MTK `MT6993`/`MT8910`, SukiSU Ultra + NyaZygisk v2.5).

Based on [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass) (Apache-2.0) and [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio) glass materials, tuned for crystal-clear translucency, crisp 45° diagonal white specular rim highlights, and readable Control Center tiles without WebUI, SHM, or companion overhead.

## Architecture & Visual Tuning

- **Minimal process scope** ([`src/glass_config.h`](src/glass_config.h)):
  - **HWUI (`libhwui.so`)**: `com.android.systemui` (Control Center, Notification Shade, Lockscreen Notifications, Lockscreen Glass Clock) and `com.miui.aod`.
  - **HyOS Impeller/Vulkan (`libhyper_os_flutter.so`)**: `com.miui.home` (Desktop Dock, Floating Dock, folders, widgets) — skips HWUI scanning inside the launcher.
  - All other processes immediately `DLCLOSE_MODULE_LIBRARY` (zero overhead in apps and games).
- **Zero-screenshot native shader pipeline** ([`src/demo_material_shader.h`](src/demo_material_shader.h), [`src/shaders/hyos_glass.frag`](src/shaders/hyos_glass.frag)):
  - High-chroma translucent glass (`saturation = 1.45–1.48`, `BlurFill` disabled) with `0.35f` shade backdrop blur scale.
  - Crisp 45° pure-white specular rim highlight (`1.65dp` width, `falloff = 3.0`) and boosted liquid-lens edge refraction.
  - **Edge-safe backdrop sampling** ([`src/demo_renderer.cpp`](src/demo_renderer.cpp)): uses `kClamp` (`SkTileMode::kClamp`) for the atlas guard band so tiles near screen edges never sample transparent-black borders.
  - **Readable Control Center**: `RegularMedium` panels use Dark-Clear glass with `luminanceRollOff` (`0.40`/`0.46`) and `applyMiGlassColor` preservation for inactive tile darkening and active toggles/sliders.
- **Platform & NyaZygisk fixes**:
  - MTK `libhwui.so` `onMakeBackground` owner chain fix (upstream Issue #4) with single-target `yili` profile ([`src/demo_hwui_profiles.inc`](src/demo_hwui_profiles.inc)).
  - `-femulated-tls` and `ThreadSlot` (`pthread_key_t` in [`src/thread_slot.h`](src/thread_slot.h)) to avoid `PT_TLS` / `TLSDESC` / `__cxa_thread_atexit` faults when `soinfo` is hidden under NyaZygisk `/memfd:zygisk-module`.
  - `3072 * 1024` shared backdrop atlas budget for `3008x1880` screens, 16 KiB ELF `PT_LOAD` alignment, and ARM64 BTI/PAC (`-mbranch-protection=standard`).

## Performance (`yili`, `Mali-G1-Ultra MC12`, 120 Hz)

Measured via `dumpsys gfxinfo`:
- `com.android.systemui`: P50 frame **6 ms**, P90 **11 ms**; GPU P50 **4 ms**, P90 **8 ms**; 1.06% jank.
- `com.miui.home`: 46.93 MB committed Impeller GPU memory, 0% idle GPU load.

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
