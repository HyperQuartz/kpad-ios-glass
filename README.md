<div align="center">

# kpad-ios-glass

**REDMI K Pad 2（HyperOS 4 / Android 16）低开销原生 iPadOS 26 Liquid Glass 液态玻璃模块**

基于 [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass) 与 [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio) 深度定制与精简：零额外截图管线、无 WebUI/SHM/伴生守护进程开销，实现通透清澈的 **45° 镜面高光边**、可读控制中心与桌面 Dock 液态玻璃。

![Version](https://img.shields.io/badge/version-v2.6.1-blue)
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
  - **iPadOS 26 Liquid Glass 光学调校（`v2.6.0`）**：克制饱和度（`1.06–1.16`）、`0.14f` 控制中心轻景深背景模糊（桌面图标轮廓清晰可辨，为磁贴折射提供高频纹理）、上下水平边主导的 3D Fresnel 高光 + 左右侧壁暗折射收边（通知栏 `0.85 dp` / 控制中心 `1.25 dp`）；控制中心面层改为中性通透水晶薄雾（`faceFill.a = 0.08`）并收敛未激活磁贴压暗权重（`darkenNeed * 0.48`）、为低饱和亮色激活磁贴引入 `lightTint` 提亮；桌面 Dock 与文件夹采用通透自适应雾度（亮背景微压暗、暗背景微提亮、小容器强边缘折射）。
  - **着色器与 Mipmap 预算精简**：裁剪 HWUI SkSL 与 HyOS SPIR-V 死分支；3 级 mipmap 金字塔（`4.0f` HWUI / `3.5f` HyOS LOD 上限）与 `24 dp` 共享图集安全保护带。
  - **边缘安全采样**（[`src/demo_renderer.cpp`](src/demo_renderer.cpp)）：使用 `SkTileMode::kClamp` 杜绝屏幕边缘图块采样到透明黑边。
  - **可读控制中心（`v2.6.0`）**：`RegularMedium` 面板使用中性通透水晶薄雾（`faceFrost = 0.12f`、`faceFill.a = 0.08`、`luminanceRollOff = 0.10–0.12`）并保留 `applyMiGlassColor`；未激活磁贴压暗权重收敛为 `darkenNeed * 0.48`，白色/浅色激活磁贴（Wi-Fi 胶囊、蓝牙圆钮等）通过 `lightTint` 保持干净透亮，同时以更饱满的 `rimBand^1.5` 镜面弧与 `0.04 + 0.26 * vertSharp` 内外倒角高光对齐 iPadOS 26。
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

前往 [Releases (v2.6.1)](https://github.com/HyperQuartz/kpad-ios-glass/releases/tag/v2.6.1) 下载 `kpad-ios-glass-v2.6.1.zip` 与 `install.sh`：

- **方式一：电脑端一键刷入**（需连接 `adb` 且已授权 Root）
  ```bash
  bash install.sh
  ```
  或 Windows PowerShell：
  ```powershell
  .\tools\install.ps1 -Reboot -Verify
  ```
- **方式二：手机端直接刷入**
  在 SukiSU / KernelSU 管理器中直接安装 `kpad-ios-glass-v2.6.1.zip` 并重启，或命令行执行：
  ```sh
  /data/adb/ksud module install /sdcard/Download/kpad-ios-glass-v2.6.1.zip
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
| `debug.kpad.suite.en` / `persist.kpad.suite.en` | `1` | HyperQuartz 全家桶全局总开关（`0` 跳过注入），开机后广播 `debug.kpad.suite.glass` |

---

## 🧩 HyperQuartz 全家桶联动生态

本系列共 5 个原生模块专为 **REDMI K Pad 2（HyperOS 4 / Android 16）** 协同设计，互不冲突，可按需搭配使用：

| 模块 | 版本 | 负责范围与联动说明 |
|---|---|---|
| [kpad-ipados-grid](https://github.com/HyperQuartz/kpad-ipados-grid) | `v2.5.5` | 横屏 `6×5` 居中收拢、竖屏 `5×6`、Dock 高度/间距/同心圆角、抽屉箭头隐藏、标签 `12 dp / w600` |
| **[kpad-ios-glass](https://github.com/HyperQuartz/kpad-ios-glass)** | `v2.6.1` | **（当前仓库）** iPadOS 26 Liquid Glass 原生着色器（锁屏/控制中心/通知中心 HWUI + 桌面 Dock/文件夹 HyOS Vulkan） |
| [kpad-ios-fonts](https://github.com/HyperQuartz/kpad-ios-fonts) | `v2.4.1` | SF Pro Text VF + 苹方 SC 全 7 档字重（为 `grid` 桌面标签与 `statusbar` / 控制中心提供 `Semibold 600` 字体源） |
| [kpad-ios-statusbar](https://github.com/HyperQuartz/kpad-ios-statusbar) | `v2.5.1` | iOS 4 态圆角胶囊电池 + 状态栏/控制中心全套 SF Symbols + `Semibold 600` / `Medium 500` + `30 dp` 侧边距 |
| [kpad-wallpaper-crop](https://github.com/HyperQuartz/kpad-wallpaper-crop) | `v2.1.0` | 竖屏 `1880×3008` 原生分辨率壁纸、横竖屏独立焦点/缩放与 `12 ms` 旋转零跳变 |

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
.\tools\build.ps1                # 编译、ELF 安全校验并输出 dist\kpad-ios-glass-v2.6.1.zip
.\tools\build.ps1 -Clean -Install -Reboot
```

## 📝 Changelog

### v2.6.1

- **编译与体积优化**：启用 `-O3 -flto=thin -fno-exceptions -fno-rtti`、函数/数据段裁剪与 `--gc-sections --icf=safe`。
- **全家桶联动**：接入 `debug.kpad.suite.en` / `persist.kpad.suite.en` 总开关与 `post-fs-data.sh` 启动信标（`debug.kpad.suite.glass`）。

### v2.6.0

- **控制中心轻景深 `14%`**：`kFixedBackdropRadiusScale` 从 `0.30f` 降至 `0.14f`，桌面图标轮廓清晰可辨，为磁贴透镜折射提供高频纹理；通知栏保持 `0.22f` 独立底幕。
- **中性通透水晶雾面**：`RegularMedium` 面层由暗灰厚重改为中性通透薄雾（`face = {1.16, 0.06, 1.06}`、`faceFill.a = 0.08`、`luminanceRollOff = 0.10–0.12`），未激活磁贴不再发暗发闷。
- **激活/未激活磁贴色彩收敛**：未激活压暗权重限制为 `darkenNeed * 0.48`，低饱和亮色激活磁贴（Wi-Fi 胶囊、蓝牙圆钮等）引入 `lightTint` 权重，保持干净透亮不发脏。
- **饱满上下镜面弧**：控制中心内倒角 `innerGain = 0.04 + 0.26 * vertSharp + 0.06 * diagSpec`，外镜面弧 `rimW = 1.25 dp`、`rimSharp = rimBand * sqrt(max(rimBand, 0.0001))`、`rimWeight = 0.08 + 0.76 * vertSharp + 0.16 * diagSpec`、`rimMax = 0.95`；通知栏参数不变。
- **全家桶版本同步**：`kpad-ipados-grid v2.5.4`、`kpad-ios-statusbar v2.4.2`。

## License & Credits

- 本仓库遵循 [Apache License 2.0](LICENSE)（第三方声明见 [`licenses/`](licenses/)）。
- 基于 [NEORUAA/HyperAppleGlass](https://github.com/NEORUAA/HyperAppleGlass)（Apache-2.0）与 [NEORUAA/Glasmio](https://github.com/NEORUAA/Glasmio)。
