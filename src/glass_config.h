// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string_view>

namespace hyperapple {

// Hardcoded iOS 26 / iPadOS 26-aligned Liquid Glass config (14% light Control Center backdrop blur so desktop icons stay crisp for tile lens refraction, 22% notification shade, minimal 3-package scope).
inline constexpr float kFixedClarity = 0.0f;
inline constexpr float kFixedTintAdjustment = (kFixedClarity - 50.0f) / 50.0f; // -1.0f
inline constexpr float kFixedBackdropRadiusScale = 0.14f;
inline constexpr float kFixedNotificationBackdropRadiusScale = 0.22f;

inline constexpr bool isHwuiTargetPackage(std::string_view package) {
    return package == "com.android.systemui" || package == "com.miui.aod";
}

inline constexpr bool isHyosTargetPackage(std::string_view package) {
    return package == "com.miui.home";
}

} // namespace hyperapple
