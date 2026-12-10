// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string_view>

namespace hyperapple {

// Hardcoded iOS 27 / HyperLight-tuned Liquid Glass config (68% shade backdrop blur scale, minimal 3-package scope).
inline constexpr float kFixedClarity = 0.0f;
inline constexpr float kFixedTintAdjustment = (kFixedClarity - 50.0f) / 50.0f; // -1.0f
inline constexpr float kFixedBackdropRadiusScale = 0.68f;
inline constexpr float kFixedNotificationBackdropRadiusScale = 0.22f;

inline constexpr bool isHwuiTargetPackage(std::string_view package) {
    return package == "com.android.systemui" || package == "com.miui.aod";
}

inline constexpr bool isHyosTargetPackage(std::string_view package) {
    return package == "com.miui.home";
}

} // namespace hyperapple
