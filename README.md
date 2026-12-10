<div align="center">

# kpad-ios-glass

**REDMI K Pad 2（HyperOS 4 / Android 16）低开销原生 iPadOS 26 Liquid Glass 液态玻璃模块**

基于 [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass) 与 [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio) 深度定制与精简：零额外截图管线、无 WebUI/SHM/伴生守护进程开销，实现通透清澈的 **45° 镜面高光边**、可读控制中心与桌面 Dock 液态玻璃。

![Version](https://img.shields.io/badge/version-v2.1.0-blue)
![Platform](https://img.shields.io/badge/HyperOS-4%20(Android%2016)-orange)
![Arch](https://img.shields.io/badge/arch-arm64--v8a-green)
![Root](https://img.shields.io/badge/Root-SukiSU%20%2F%20KernelSU%20%2B%20NyaZygisk-lightgrey)

</div>

---

## 📱 目标设备与适配环境

| 项目 | 实测规格 / 版本 |
|---|---|
| **目标机型** | **REDMI K Pad 2**（型号 `26048RP6AC`，代号 `yili`） |
| **屏幕与 GPU** | `3008 × 1880` / `1880 × 3008` · 120 Hz · `Mali-G1-Ultra MC12` |
| **系统版本** | `HyperOS 4.0.4.0.XAKCNXM.D02` · `Android 16`（SDK 36）· 内核 `6.12.69-android16` |
| **Root 与注入** | `SukiSU v3.0.0 (LKM)` + `NyaZygisk v2.5`（Zygisk + HyOS Runtime） |
| **联动模块** | 与 [kpad-ipados-grid](https://github.com/HyperQuartz/kpad-ipados-grid) 共同注入 `com.miui.home`：`grid` 负责 Dock 几何与同心胶囊圆角，本模块负责 Dock 液态玻璃折射与高光边框 |

---

## ✨ 架构设计与光学调校

- **极简进程作用域**（[`src/glass_config.h`](src/glass_config.h)）：
  - **HWUI（`libhwui.so`）**：仅作用于 `com.android.systemui`（控制中心、通知栏、锁屏通知、锁屏玻璃时钟）与 `com.miui.aod`。
  - **HyOS Impeller / Vulkan（`libhyper_os_flutter.so`）**：仅作用于 `com.miui.home`（桌面 Dock、悬浮 Dock、文件夹、小组件），桌面进程内自动跳过 17 MB HWUI ELF 扫描。
  - 其余全部应用与游戏进程立即执行 `DLCLOSE_MODULE_LIBRARY`，零驻留开销。
- **零截图原生着色器管线**（[`src/demo_material_shader.h`](src/demo_material_shader.h)、[`src/shaders/hyos_glass.frag`](src/shaders/hyos_glass.frag)）：
  - **iPadOS 26 Liquid Glass 光学调校**：克制饱和度（`1.08–1.18`）、`0.68f` 阴影背景模糊缩放、锁屏时钟/通知/按钮的 3D Fresnel 边缘透光与 `0.95–1.25 dp` 锐利斜向高光边。
  - **着色器与 Mipmap 预算精简**：裁剪 HWUI SkSL 与 HyOS SPIR-V 死分支；3 级 mipmap 金字塔（`4.0f` HWUI / `3.5f` HyOS LOD 上限）与 `24 dp` 共享图集安全保护带。
  - **边缘安全采样**（[`src/demo_renderer.cpp`](src/demo_renderer.cpp)）：使用 `SkTileMode::kClamp` 杜绝屏幕边缘图块采样到透明黑边。
  - **可读控制中心**：`RegularMedium` 面板使用清透磨砂（`faceFrost = 0.12f`）并保留 `applyMiGlassColor`，兼顾未激活磁贴压暗与激活滑块对比度。
  - **独立通知栏水晶玻璃（`v2.1.0`）**：`NotificationCard` 与控制中心完全隔离，采用独立 `0.22f` 轻景深底幕、晶透散焦（`faceFrost = 0.54f` + 10% 宽模糊）、强化边缘凸透镜折射、黑透水晶镀膜与 45° 锐利镜面亮边；通过 `KeyguardManager.isKeyguardLocked()` 区分锁屏与解锁态，锁屏态自动保持原 `RegularMedium` 清透质感，仅在解锁下拉通知栏时启用 `NotificationCard`。
- **平台与 NyaZygisk 兼容性修复**：
  - 修复联发科 `libhwui.so` `onMakeBackground` owner 链，并收敛为 `yili` 专用画像（[`src/demo_hwui_profiles.inc`](src/demo_hwui_profiles.inc)）。
  - 启用 `-femulated-tls` 与 `ThreadSlot`（`pthread_key_t`），规避 NyaZygisk `/memfd:zygisk-module` 隐藏 `soinfo` 下的 `PT_TLS` / `TLSDESC` 崩溃；支持 16 KiB ELF 页对齐与 ARM64 BTI/PAC。

## 📊 实测性能（`yili`，120 Hz）

通过 `adb shell dumpsys gfxinfo com.android.systemui` 实测：
- **稳态（6,676 帧）**：P50 帧耗时 **5 ms**、P90 **11 ms**；GPU P50 **3 ms**、P90 **7 ms**；掉帧率仅 **1.03%**。
- **冷启动检验（413 帧）**：GPU P90 **8 ms**、P99 **9 ms**，0 着色器报错。

---

## 📦 安装使用

前往 [Releases (v2.1.0)](https://github.com/HyperQuartz/kpad-ios-glass/releases/tag/v2.1.0) 下载 `kpad-ios-glass-v2.1.0.zip` 与 `install.sh`：

- **方式一：电脑端一键刷入**（需连接 `adb` 且已授权 Root）
  ```bash
  bash install.sh
  ```
  或 Windows PowerShell：
  ```powershell
  .\tools\install.ps1 -Reboot -Verify
  ```
- **方式二：手机端直接刷入**
  在 SukiSU / KernelSU 管理器中直接安装 `kpad-ios-glass-v2.1.0.zip` 并重启，或命令行执行：
  ```sh
  /data/adb/ksud module install /sdcard/Download/kpad-ios-glass-v2.1.0.zip
  reboot
  ```

---

## ⚙️ 调试开关（`debug.kpad.glass.*`）

兼容保留原 `persist.kpadglass.*` 属性，同时支持与全家桶一致的 `debug.kpad.glass.*` / `persist.kpad.glass.*` 命名：

| 属性 | 默认值 | 说明 |
|---|---|---|
| `debug.kpad.glass.en` / `persist.kpad.glass.en` | `1` | 总开关（设为 `0` 时跳过注入并立即卸载，重启桌面/SystemUI 生效） |
| `debug.kpad.glass.debug` / `persist.kpadglass.debug` | `0` | 诊断日志开关（`1` 开启，查看 `adb logcat -s KPadIosGlass`） |
| `debug.kpad.glass.material` / `persist.kpadglass.material` | 空 | 调试开启时覆盖材质预设 |

---

## 🧩 HyperQuartz 全家桶联动生态

本系列共 5 个原生模块专为 **REDMI K Pad 2（HyperOS 4 / Android 16）** 协同设计，互不冲突，可按需搭配使用：

| 模块 | 版本 | 负责范围与联动说明 |
|---|---|---|
| [kpad-ipados-grid](https://github.com/HyperQuartz/kpad-ipados-grid) | `v2.0.0` | 横屏 `6×5` 居中收拢、竖屏 `5×6`、Dock 高度/间距/同心圆角、抽屉箭头隐藏、标签 `12 dp / w600` |
| **[kpad-ios-glass](https://github.com/HyperQuartz/kpad-ios-glass)** | `v2.1.0` | **（当前仓库）** iPadOS 26 Liquid Glass 原生着色器（锁屏/控制中心/通知中心 HWUI + 桌面 Dock/文件夹 HyOS Vulkan） |
| [kpad-ios-fonts](https://github.com/HyperQuartz/kpad-ios-fonts) | `v2.0.0` | SF Pro Text VF + 苹方 SC 全 7 档字重（为 `grid` 桌面标签与 `statusbar` 时间提供 `Semibold 600` 字体源） |
| [kpad-ios-statusbar](https://github.com/HyperQuartz/kpad-ios-statusbar) | `v2.0.0` | iOS 圆角胶囊电池 + 115 个同轴 SF Symbols 状态栏图标 + `Semibold 600` 时钟/日期 |
| [kpad-wallpaper-crop](https://github.com/HyperQuartz/kpad-wallpaper-crop) | `v2.0.0` | 竖屏 `1880×3008` 原生分辨率壁纸、横竖屏独立焦点/缩放与 `12 ms` 旋转零跳变 |

---

## 📂 目录结构与构建

```text
src/                 HWUI / HyOS Vulkan 液态玻璃钩子与 SPIR-V 着色器源码
module/              KernelSU / SukiSU 模块配置（module.prop、customize.sh、zn_modules.txt）
tools/               CMake 构建、ELF 安全校验、着色器编译与安装脚本
licenses/            Apache-2.0 及第三方开源声明
```

需要 Android NDK（已测试 `30.0.16248370`）、Python 3、CMake >= 3.22 与 Ninja：

```powershell
.\tools\build.ps1                # 编译、ELF 安全校验并输出 dist\kpad-ios-glass-v2.1.0.zip
.\tools\build.ps1 -Clean -Install -Reboot
```

## License & Credits

- 本仓库遵循 [Apache License 2.0](LICENSE)（第三方声明见 [`licenses/`](licenses/)）。
- 基于 [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass)（Apache-2.0）与 [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio)。
