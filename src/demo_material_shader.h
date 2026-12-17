// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "glasmio_kernels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <string>
#include <string_view>
#include <type_traits>

namespace hyperapple {

enum class DemoMaterial { GlassButton, RegularMedium, NotificationCard, LockscreenClock };

inline constexpr float kRegularMediumReferenceExtentDp = 148.0f;
inline constexpr float kRegularMediumFaceFrost = 0.12f;
inline constexpr float kNotificationCardFaceFrost = 0.54f;

struct DemoMaterialInputs {
    float width = 0.0f;
    float height = 0.0f;
    std::array<float, 4> cornerRadii{};  // Top-left, top-right, bottom-right, bottom-left.
    float density = 1.0f;
    float captureScale = 1.0f;
    float tintAdjustment = 0.0f;
    DemoMaterial material = DemoMaterial::GlassButton;
    std::array<float, 2> captureOrigin{};  // Position of the surface in the mip-0 capture.
    std::array<float, 2> atlasBaseSize{};
    float atlasLastLevel = 0.0f;
    float atlasMipRow = 0.0f;  // 0 = column to the right, 1 = row below.
    std::array<float, 2> outputOrigin{};  // Full-resolution guard around the surface.
    float displayHeadroom = 1.0f;  // Use 1 for SDR and when HDR ratio is unavailable.
    bool dark = false;
};

// SkRuntimeEffect uniform data in source declaration order. The shader has one child,
// `content`, bound to the packed mip atlas. Level zero must be the original capture.
struct DemoMaterialUniforms {
    std::array<float, 2> size;
    std::array<float, 4> cornerRadii;
    std::array<float, 2> nativeAtlasBaseSize;
    float nativeAtlasLastLevel;
    float nativeAtlasMipRow;
    std::array<float, 2> captureOrigin;
    float pointScale;
    std::array<float, 2> nativeAtlasRadii;
    std::array<float, 3> nativeAtlasBlurParameters;
    std::array<float, 4> nativeAtlasLensParameters;
    std::array<float, 3> nativeAtlasFillWeights;
    float nativeAtlasOuterOpacity;
    float materialOpacity;
    std::array<float, 4> face;
    std::array<float, 4> faceFill;
    float luminanceRollOff;
    std::array<std::array<float, 4>, 4> nativeVibrantRows;
    std::array<float, 4> nativeVibrantBias;
    std::array<float, 2> nativeVibrantClamp;
    std::array<float, 2> nativeOutputOrigin;
    std::array<float, 2> nativeOutputSize;
    float nativeOutputScale;
    float nativeOutputDensity;
    std::array<float, 2> nativeTextureOrigin;
    float nativeClearFraction;
    float nativeEdgeAlpha;
    float nativeKeyThreshold;
    std::array<float, 2> nativeTopHighlight;
    std::array<float, 4> nativeIdleColor;
    std::array<float, 4> nativeOverlayColor;
};

static_assert(std::is_standard_layout_v<DemoMaterialUniforms>);
static_assert(std::is_trivially_copyable_v<DemoMaterialUniforms>);
static_assert(sizeof(DemoMaterialUniforms) == 79 * sizeof(float));
static_assert(offsetof(DemoMaterialUniforms, nativeAtlasLastLevel) == 8 * sizeof(float));
static_assert(offsetof(DemoMaterialUniforms, materialOpacity) == 26 * sizeof(float));
static_assert(offsetof(DemoMaterialUniforms, nativeOutputOrigin) == 58 * sizeof(float));

inline float demoMaterialExtentDp(const DemoMaterialInputs& input) {
    // MaterialsDemo's Glass button uses the default Regular recipe at its 50 dp height.
    return (input.material == DemoMaterial::RegularMedium || input.material == DemoMaterial::NotificationCard)
        ? std::min(input.width, input.height) / input.density : 50.0f;
}

inline float demoMaterialCaptureScale(DemoMaterial material) {
    return (material == DemoMaterial::RegularMedium || material == DemoMaterial::NotificationCard)
        ? 50.0f / kRegularMediumReferenceExtentDp : 0.5f;
}

inline float demoMaterialOuterAmountDp(float extentDp) {
    return std::max(16.0f, extentDp * 0.25f);
}

inline float demoMaterialLod(float radius) {
    const float packed = radius * 1.6f;
    return std::max(std::log2(packed < 2.0f ? 1.0f + packed * 0.5f : packed), 0.0f);
}

inline DemoMaterialUniforms makeDemoMaterialUniforms(const DemoMaterialInputs& input) {
    DemoMaterialUniforms result{};
    result.size = {input.width * input.captureScale, input.height * input.captureScale};
    const float largestRadius = std::min(result.size[0], result.size[1]) * 0.5f;
    for (std::size_t corner = 0; corner < result.cornerRadii.size(); ++corner) {
        result.cornerRadii[corner] = std::clamp(
            input.cornerRadii[corner] * input.captureScale, 0.0f, largestRadius);
    }
    result.nativeAtlasBaseSize = input.atlasBaseSize;
    result.nativeAtlasLastLevel = input.atlasLastLevel;
    result.nativeAtlasMipRow = input.atlasMipRow;
    result.captureOrigin = input.captureOrigin;
    result.pointScale = input.density * input.captureScale;

    const float extentDp = demoMaterialExtentDp(input);
    const bool isClock = input.material == DemoMaterial::LockscreenClock;
    const bool shadePanel = input.material == DemoMaterial::RegularMedium;
    const bool isNotification = input.material == DemoMaterial::NotificationCard;
    const bool darkGlass = input.dark || shadePanel || isNotification;
    // Use the demo card's center frost across the face of all Medium controls.
    // The shader still applies its silhouette transition and refraction.
    const float faceFrost = isClock ? 0.12f
        : (isNotification ? kNotificationCardFaceFrost
                          : (shadePanel ? kRegularMediumFaceFrost : 0.28f));
    const float innerHeight = isClock ? 16.0f
        : (isNotification ? std::min(extentDp * 0.20f, 15.0f)
                          : (shadePanel ? std::min(extentDp * 0.20f, 15.0f) : 11.0f));
    const float innerAmount = isClock ? 28.0f
        : (isNotification ? std::min(extentDp * 0.42f, 36.0f)
                          : (shadePanel ? std::min(extentDp * 0.38f, 34.0f) : 20.0f));
    const float outerHeight = isClock ? 9.0f
        : (isNotification ? std::max(10.0f, extentDp * 0.14f)
                          : (shadePanel ? std::max(12.0f, extentDp * 0.16f) : 12.0f));
    const float outerAmount = isClock ? 12.0f
        : (isNotification ? std::min(demoMaterialOuterAmountDp(extentDp), 20.0f)
                          : (shadePanel ? std::min(demoMaterialOuterAmountDp(extentDp), 18.0f) : 14.0f));
    const float point = result.pointScale;
    result.nativeAtlasRadii = isClock ? std::array{0.55f * point, 4.0f * point}
        : (isNotification ? std::array{2.6f * point, 4.0f * point}
                          : (shadePanel ? std::array{0.72f * point, 4.0f * point}
                                        : std::array{1.15f * point, 4.0f * point}));
    result.nativeAtlasBlurParameters = {-extentDp * 0.5f, faceFrost, faceFrost};
    result.nativeAtlasLensParameters = {
        innerHeight > 0.0f ? 1.0f / (innerHeight * point) : 0.0f, -innerAmount * point,
        1.0f / (outerHeight * point), outerAmount * point,
    };
    result.nativeAtlasFillWeights = isNotification
        ? std::array{0.0f, 0.0f, 0.10f} : std::array{0.0f, 0.0f, 0.0f};
    result.nativeAtlasOuterOpacity = isClock ? 0.35f : (isNotification ? 0.38f : (shadePanel ? 0.36f : 0.32f));

    result.materialOpacity = 1.0f;
    if (isClock) {
        result.face = input.dark ? std::array{1.10f, 0.14f, 1.18f, 1.0f}
                                 : std::array{1.08f, 0.12f, 1.16f, 1.0f};
        result.faceFill = input.dark ? std::array{0.96f, 0.98f, 1.0f, 0.18f}
                                     : std::array{0.98f, 0.99f, 1.0f, 0.16f};
        result.luminanceRollOff = input.dark ? 0.0f : 0.08f;
    } else if (isNotification) {
        result.face = {0.88f, 0.01f, 0.80f, 1.0f};
        result.faceFill = input.dark ? std::array{0.03f, 0.04f, 0.06f, 0.24f}
                                     : std::array{0.03f, 0.04f, 0.06f, 0.20f};
        result.luminanceRollOff = input.dark ? 0.30f : 0.28f;
    } else if (shadePanel) {
        result.face = {1.16f, 0.06f, 1.06f, 1.0f};
        result.faceFill = input.dark ? std::array{0.78f, 0.80f, 0.84f, 0.08f}
                                     : std::array{0.85f, 0.87f, 0.90f, 0.08f};
        result.luminanceRollOff = input.dark ? 0.12f : 0.10f;
    } else {
        result.face = input.dark ? std::array{1.10f, 0.11f, 1.14f, 1.0f}
                                 : std::array{1.08f, 0.10f, 1.12f, 1.0f};
        result.faceFill = input.dark ? std::array{0.92f, 0.95f, 1.0f, 0.14f}
                                     : std::array{0.98f, 0.99f, 1.0f, 0.16f};
        result.luminanceRollOff = input.dark ? 0.06f : 0.04f;
    }
    result.nativeVibrantRows = {{
        {1.1201999187f, -0.1894000024f, -0.0189999994f, 0.0f},
        {-0.0562999994f, 0.9870999455f, -0.0190999992f, 0.0f},
        {-0.0562999994f, -0.1893000007f, 1.1574000120f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f},
    }};
    result.nativeVibrantBias = {0.1471000016f, 0.1471000016f, 0.1471000016f, 0.0f};
    result.nativeVibrantClamp = {1.2f, 0.0f};
    result.nativeOutputOrigin = input.outputOrigin;
    result.nativeOutputSize = {input.width, input.height};
    result.nativeOutputScale = input.captureScale;
    result.nativeOutputDensity = input.density;
    result.nativeTextureOrigin = input.captureOrigin;
    result.nativeClearFraction = 0.0f;
    result.nativeEdgeAlpha = isNotification ? 1.0f : 0.0f;
    const float headroomProgress = std::isfinite(input.displayHeadroom)
        ? (std::clamp(input.displayHeadroom, 1.0f, 1.2f) - 1.0f) / (1.2f - 1.0f) : 0.0f;
    constexpr float darkAngle = 1.3089969389957472f;
    const float regularAngle = darkGlass ? darkAngle
        : 1.8500490071139892f + (1.6755160819145563f - 1.8500490071139892f) * headroomProgress;
    result.nativeKeyThreshold = isClock ? (input.dark ? 1.0f : -1.0f) : std::cos(regularAngle);
    result.nativeTopHighlight = {0.0f, 0.0f};
    return result;
}

namespace demo_material_detail {

// The no-fill/no-tint endpoint does not consume the full Glasmio fill and tint stack.
inline constexpr std::string_view kEndpoint = glasmio::kNavigationMaterialEndpointNoFillNoTint;
inline constexpr auto kFillUniformsStart = kEndpoint.find("uniform float fillCount;");
inline constexpr auto kEndpointBodyStart = kEndpoint.find("float materialLum(");
static_assert(kFillUniformsStart != std::string_view::npos && kEndpointBodyStart != std::string_view::npos &&
              kFillUniformsStart < kEndpointBodyStart);

inline constexpr std::string_view kAnalyticField = R"(
float3 demoMaterialField(float2 p) { return glassField(p * nativeOutputScale, 0.0); }
)";

inline constexpr std::string_view kNormalUniforms = R"(
uniform shader nativeNormal;
uniform float normalDepth;
)";

inline constexpr std::string_view kNormalField = R"(
float3 demoMaterialField(float2 p) {
    float2 outside = max(max(-p, p - nativeOutputSize), float2(0.0));
    float4 encoded = float4(nativeNormal.eval(p));
    float2 gradient = encoded.xy * 2.0 - 1.0;
    float magnitude = dot(gradient, gradient);
    if (encoded.a >= 1.0 && encoded.z >= 1.0) {
        float distance = outside.x > 0.0 || outside.y > 0.0
            ? length(outside) * nativeOutputScale : -10000.0;
        return float3(distance, 1.0, 0.0);
    }
    gradient = magnitude >= .0001 ? gradient * inversesqrt(magnitude) : float2(1.0, 0.0);

    float depth = encoded.z;
    if (encoded.a > 0.0 && depth > 0.0) {
        // Invert the producer's quintic remapping of sqrt(distance / edge).
        // Solving for its complement keeps the derivative stable near the flat endpoint.
        float gap = 1.0 - min(depth, .999999);
        float t = pow(gap * .4, .3333333333);
        for (int i = 0; i < 3; ++i) {
            float t2 = t * t;
            float residual = t2 * t * (2.5 + t * (-1.875 + .375 * t)) - gap;
            t -= residual / (t2 * (7.5 + t * (-7.5 + 1.875 * t)));
        }
        depth = (1.0 - t) * (1.0 - t);
    } else if (depth >= 0.0) {
        // An empty or alpha-clamped pixel provides no valid signed exterior distance.
        return float3(10000.0, gradient);
    }
    float distance = -depth * normalDepth;
    if (outside.x > 0.0 || outside.y > 0.0) distance = max(distance, length(outside));
    return float3(distance * nativeOutputScale, gradient);
}
)";

inline constexpr std::string_view kMiGlassColor = R"(
uniform float4 miGlassTint;
uniform float4 miGlassTintBackdrop;
uniform float4 miGlassTone;
uniform float4 miGlassLuminanceCurve;
uniform float4 miGlassLuminance;
uniform float2 miGlassTintFilter;

// Private to the shader invocation and shared by the face and edge completion.
float4 miGlassTintFactor = float4(1.0, 1.0, 1.0, 0.0);

float miGlassLuma(float3 color) {
    return dot(color, float3(.2126, .7152, .0722));
}
float3 miGlassAdjust(float3 color, float saturation, float brightness) {
    float luma = dot(color, float3(.2125, .7153, .0721));
    return mix(float3(luma), color, saturation) + brightness;
}
float3 miGlassDarker(float3 color) {
    if (miGlassTintFilter.y == 0.0) return color;
    float luma = miGlassLuma(color);
    float start = miGlassLuminance.z;
    float end = miGlassLuminance.w;
    float weight = end > start ? smoothstep(start, end, luma)
                 : end < start ? 1.0 - smoothstep(end, start, luma) : step(start, luma);
    return mix(color, float3(.07874, .02848, .09278), miGlassTintFilter.y * weight);
}
float4 computeMiGlassTintFactor(float4 coarseBg) {
    if (miGlassTint.a == 0.0 && miGlassTintBackdrop.x == 1.0 && miGlassTintBackdrop.y == 0.0) {
        return float4(1.0, 1.0, 1.0, 0.0);
    }
    float3 backdrop = float3(1.0);
    if (miGlassTintBackdrop.x != 1.0) {
        float4 wideBlur = coarseBg;
        backdrop = miGlassAdjust(miGlassDarker(wideBlur.rgb / max(wideBlur.a, .000001)),
            miGlassTintBackdrop.z, miGlassTintBackdrop.w);
        backdrop = mix(backdrop, float3(1.0), miGlassTintBackdrop.x);
    }
    float luminance = clamp(miGlassLuma(backdrop), 0.0, 1.0);
    float burn = pow(luminance, miGlassTintFilter.x) - .5;
    float ratio = .8 * mix(luminance, 1.0, 1.587 * burn * burn * burn + .5);
    float3 tint = mix(float3(1.0), backdrop, ratio);
    float tintMean = dot(tint, float3(1.0 / 3.0));
    tint = mix(float3(tintMean), tint, smoothstep(0.0, .4, length(backdrop - tintMean)));
    tint = mix(tint, miGlassTint.rgb, miGlassTint.a);
    return float4(tint, miGlassTintBackdrop.y * ratio);
}
float4 applyMiGlassColor(float4 face, bool isClock) {
    float alpha = face.a;
    if (alpha <= .000001) return face;
    float3 color = miGlassDarker(face.rgb / alpha);
    if (miGlassLuminance.x != 0.0) {
        float luma = clamp(miGlassLuma(color), 0.0, 1.0);
        float4 c = miGlassLuminanceCurve;
        float adjusted = clamp(((c.x * luma + c.y) * luma + c.z) * luma + c.w, 0.0, 1.0);
        if (miGlassLuminance.y > .5) {
            float ratio = adjusted / max(luma, .01) * smoothstep(0.0, .1, luma);
            color *= mix(1.0, ratio, miGlassLuminance.x);
        } else {
            color = mix(color, float3(adjusted), miGlassLuminance.x);
        }
    }
    color = miGlassAdjust(color, miGlassTone.x, miGlassTone.y);
    if (miGlassTint.a != 0.0 || miGlassTintBackdrop.x != 1.0 || miGlassTintBackdrop.y != 0.0) {
        color = mix(color * miGlassTintFactor.rgb, miGlassTintFactor.rgb, miGlassTintFactor.a);
    }
    float baseLuma = miGlassLuma(face.rgb / alpha);
    float hostLuma = miGlassLuma(color);
    float tintChroma = max(max(miGlassTint.r, miGlassTint.g), miGlassTint.b)
                     - min(min(miGlassTint.r, miGlassTint.g), miGlassTint.b);
    float hostWeight;
    if (isClock) {
        hostWeight = mix(0.06, 0.70, smoothstep(0.08, 0.35, tintChroma * miGlassTint.a));
    } else if (nativeEdgeAlpha > 0.5) {
        float darkenNeed = smoothstep(-0.02, 0.08, baseLuma - hostLuma);
        hostWeight = max(0.08, darkenNeed * 0.40);
    } else {
        float darkenNeed = smoothstep(-0.02, 0.08, baseLuma - hostLuma);
        float lightTint = smoothstep(0.55, 0.85, miGlassLuma(miGlassTint.rgb));
        float activeNeed = max(smoothstep(0.06, 0.22, tintChroma * miGlassTint.a),
                               max(smoothstep(0.28, 0.58, miGlassTint.a),
                                   lightTint * smoothstep(0.14, 0.36, miGlassTint.a)));
        hostWeight = max(0.12, max(darkenNeed * 0.48, activeNeed));
    }
    return mix(face, float4(color * alpha, alpha), hostWeight);
}
float4 finishMiGlassColor(float4 completed, float3 original) {
    float alpha = completed.a;
    if (alpha <= .000001 || (miGlassTone.z == 1.0 && miGlassTone.w == 0.0)) return completed;
    // Glasmio stores signed source-over contributions to the original backdrop.
    float3 color = completed.rgb + (1.0 - alpha) * original;
    if (miGlassTone.z != 1.0) {
        color = pow(max(color, float3(0.0)), float3(miGlassTone.z));
        if (alpha < 1.0) alpha = pow(alpha, miGlassTone.z);
    }
    if (miGlassTone.w > 0.0) {
        color = mix(clamp(color, 0.0, 1.0), miGlassTint.rgb, miGlassTone.w);
    }
    return float4(color - (1.0 - alpha) * original, alpha);
}
)";

inline constexpr std::string_view kMiGlassBackdrop = R"(
    miGlassTintFactor = computeMiGlassTintFactor(coarseBg);
)";

inline constexpr std::string_view kCompletionBindings = R"(
float4 nativeCompletionFaceForAppearance(float4 sampled, bool targetAlternate, bool sourceAlternate) {
    float4 result = sampled;
    if (materialOpacity > 0.0) result = mix(result, endpoint_navigationMaterialFaceRaw(result), materialOpacity);
)";

inline constexpr std::string_view kCompletionBindingsEnd = R"(
    return result;
}
)";

inline constexpr std::string_view kCompletionShape = R"(
    float2 p = coordinate - nativeOutputOrigin;
    float3 rawShapeField = demoMaterialField(p);
    float3 field = float3(rawShapeField.x / nativeOutputScale, rawShapeField.yz);
    float coverage = nativeGlassShapeCoverage(field, 1.0);
    if (coverage <= 0.0) return half4(0.0);
    float2 samplePoint = nativeTextureOrigin + p * nativeOutputScale;
    float4 filtered = nativeAtlasFiltered(samplePoint, rawShapeField);
    float4 coarseBg = nativeAtlasSample(samplePoint, nativeGlassLod(nativeAtlasRadii.y));
    float3 coarseRgb = clamp(coarseBg.rgb / max(coarseBg.a, 1e-6), 0.0, 1.0);
    float bgLuma = clamp(dot(coarseRgb, float3(0.2126, 0.7152, 0.0722)), 0.0, 1.0);
    float brightFactor = smoothstep(0.52, 0.90, bgLuma);
    float darkFactor = 1.0 - smoothstep(0.06, 0.30, bgLuma);
)";

inline constexpr std::string_view kCompletionOriginal = R"(
    float4 originalRaw = float4(0.0);
    float3 original = float3(0.0);
    if (coverage != 1.0 || filtered.a != 1.0) {
        originalRaw = nativeAtlasBilinear(samplePoint, 0);
        original = nativeAtlasFlush(originalRaw.rgb / max(originalRaw.a, .000001));
    }
)";

inline constexpr std::string_view kCompletionCall = R"(
    if (nativeEdgeAlpha <= 0.5 && brightFactor > 0.0) {
        filtered = mix(filtered, coarseBg, 0.14 * brightFactor);
    }
    float4 completed = nativeCompletionFaceForAppearance(filtered, false, false);
    completed.rgb *= mix(1.0, (nativeEdgeAlpha > 0.5) ? 0.94 : 0.88, brightFactor);
    if (nativeEdgeAlpha <= 0.5 && darkFactor > 0.0) {
        float dm = (nativeKeyThreshold > 0.0 ? 0.035 : 0.055) * darkFactor;
        completed.rgb = max(completed.rgb - dm * completed.a, float3(0.0));
    }
    if (field.x > -7.5 * nativeOutputDensity) {
        bool isDarkGlass = nativeKeyThreshold > 0.0;
        bool isNotifCard = nativeEdgeAlpha > 0.5;
        float rimD = -field.x;
        float2 rimN = field.yz / max(length(field.yz), .0001);
        float3 baseCol = clamp(completed.rgb / max(completed.a, .000001), 0.0, 1.0);
        float localLuma = materialLum(baseCol);
        float brightGuard = isDarkGlass ? 0.0 : smoothstep(0.78, 0.96, localLuma);
        float adaptiveBright = max(brightGuard, brightFactor * (isDarkGlass ? 0.65 : 1.0));
        float darkRimBoost = mix(1.0, 1.22, darkFactor);
        float chroma = max(max(baseCol.r, baseCol.g), baseCol.b) - min(min(baseCol.r, baseCol.g), baseCol.b);
        float3 tintedRim = clamp(baseCol * 1.40 + 0.36, 0.0, 1.0);
        float rimTintScale = isNotifCard ? 0.18 : (isDarkGlass ? 0.58 : 0.30);
        float3 rimColor = mix(float3(1.0), tintedRim, smoothstep(0.05, 0.25, chroma) * rimTintScale);

        float vertSpec = abs(rimN.y);
        float vertSharp = vertSpec * vertSpec;
        float sideSpec = 1.0 - vertSpec;
        float ds = clamp(abs(dot(rimN, float2(0.70710678, 0.70710678))), 0.0, 1.0);
        float diagSpec = ds * ds * sqrt(sqrt(ds));

        // Soft Fresnel inner bevel glow (top/bottom horizontal edges dominant, matching iPadOS 26)
        float minDimDp = min(nativeOutputSize.x, nativeOutputSize.y) / max(nativeOutputDensity, 1.0);
        float sizeScale = clamp(minDimDp / 52.0, 0.58, 1.0);
        float bevelSpan = (isNotifCard ? 3.2 : 7.0) * sizeScale;
        float bevelT = clamp(1.0 - rimD / (bevelSpan * nativeOutputDensity), 0.0, 1.0);
        float innerGain = isNotifCard
            ? (0.02 + 0.14 * vertSharp + 0.04 * diagSpec)
            : (0.04 + 0.26 * vertSharp + 0.06 * diagSpec);
        float innerGlow = bevelT * bevelT * bevelT * innerGain * (1.0 - 0.55 * adaptiveBright);
        completed = float4(rimColor * innerGlow + completed.rgb * (1.0 - innerGlow),
                           innerGlow + completed.a * (1.0 - innerGlow));

        if (rimD < 2.4 * nativeOutputDensity) {
            // Outer dark glass-wall contour (strongest along left/right vertical walls, works in dark & light scenes)
            float outerBand = smoothstep(0.95 * nativeOutputDensity, 0.0, rimD)
                * smoothstep(-0.4, 0.35, rimD);
            float sideDark = outerBand * (0.14 + 0.24 * sideSpec * sideSpec + 0.14 * adaptiveBright);
            completed.rgb *= 1.0 - clamp(sideDark, 0.0, 0.42);

            float rimW = (isNotifCard ? 0.85 : 1.25) * nativeOutputDensity * mix(0.78, 1.0, sizeScale);
            float rimBand = smoothstep(rimW, 0.0, rimD) * smoothstep(-0.6, 0.45, rimD);
            float rimSharp = rimBand * sqrt(max(rimBand, 0.0001));
            float rimWeight = isNotifCard
                ? (0.06 + 0.56 * vertSharp + 0.18 * diagSpec)
                : (0.08 + 0.76 * vertSharp + 0.16 * diagSpec);
            float rimMax = isNotifCard ? 0.86 : 0.95;
            float rimAlpha = clamp(rimSharp * rimWeight * darkRimBoost * (1.0 - 0.24 * adaptiveBright), 0.0, rimMax);
            completed = float4(rimColor * rimAlpha + completed.rgb * (1.0 - rimAlpha),
                               rimAlpha + completed.a * (1.0 - rimAlpha));
        }
    }
)";

inline constexpr std::string_view kClockCompletionCall = R"(
    float4 completed = nativeCompletionFaceForAppearance(filtered, false, false);
    float rimD = -field.x;
    float bevelPx = clamp(normalDepth, 6.0 * nativeOutputDensity, 14.0 * nativeOutputDensity);
    if (rimD > -1.0 && rimD < bevelPx) {
        bool isDarkClock = nativeKeyThreshold > 0.0;
        float2 rimN = field.yz / max(length(field.yz), .0001);
        float3 baseCol = clamp(completed.rgb / max(completed.a, .000001), 0.0, 1.2);
        float localLuma = materialLum(baseCol);
        float brightGuard = isDarkClock ? 0.0 : smoothstep(0.78, 0.96, localLuma);
        float adaptiveBright = max(brightGuard, brightFactor * (isDarkClock ? 0.60 : 1.0));
        float darkRimBoost = mix(1.0, 1.20, darkFactor);

        float u = clamp(rimD / max(bevelPx, 1.0), 0.0, 1.0);
        float sinT = 1.0 - u;
        float cosT = sqrt(max(1.0 - sinT * sinT, 0.04));
        float fresnel = pow(clamp(1.0 - cosT, 0.0, 1.0), 1.85);
        float vertSpec = abs(rimN.y);
        float vertSharp = vertSpec * vertSpec;
        float sideSpec = 1.0 - vertSpec;
        float ds = clamp(abs(dot(rimN, float2(0.70710678, 0.70710678))), 0.0, 1.0);
        float diagSpec = ds * ds;

        // Smooth luminous inner bevel glow (brightest along top/bottom bars and rounded domes)
        float bevelLight = fresnel * (0.35 + 0.52 * vertSharp + 0.18 * diagSpec);
        float glowAlpha = clamp(bevelLight * (isDarkClock ? 0.34 : 0.30) * (1.0 - 0.55 * adaptiveBright), 0.0, 0.45);
        float3 glowColor = mix(float3(1.0), clamp(baseCol * 1.15 + 0.32, 0.0, 1.0), 0.25);
        completed = float4(glowColor * glowAlpha + completed.rgb * (1.0 - glowAlpha),
                           glowAlpha + completed.a * (1.0 - glowAlpha));

        if (rimD < 2.6 * nativeOutputDensity) {
            float outerBand = smoothstep(0.95 * nativeOutputDensity, 0.0, rimD)
                * smoothstep(-0.4, 0.35, rimD);
            float sideDark = outerBand * (0.08 + 0.18 * sideSpec * sideSpec + 0.14 * adaptiveBright);
            completed.rgb *= 1.0 - clamp(sideDark, 0.0, 0.38);

            float rimW = 1.25 * nativeOutputDensity;
            float rimBand = smoothstep(rimW, 0.0, rimD) * smoothstep(-0.6, 0.45, rimD);
            float rimSharp = rimBand * rimBand;
            float rimWeight = 0.18 + 0.50 * vertSharp + 0.18 * diagSpec;
            float rimAlpha = clamp(rimSharp * rimWeight * darkRimBoost * (1.0 - 0.25 * adaptiveBright), 0.0, 0.92);
            float3 rimColor = mix(float3(1.0), clamp(baseCol * 1.10 + 0.35, 0.0, 1.0), 0.18);
            completed = float4(rimColor * rimAlpha + completed.rgb * (1.0 - rimAlpha),
                               rimAlpha + completed.a * (1.0 - rimAlpha));
        }
    }
)";

inline constexpr std::string_view kPressUniforms = R"(
uniform shader nativePress;
uniform float pressStrength;
)";

inline constexpr std::string_view kPressCompletion = R"(
    if (pressStrength > 0.0) {
        float press = float(nativePress.eval(p).a);
        if (press > 0.0) {
            float pressWeight = press * press * pressStrength;
            float gain = nativeKeyThreshold > 0.0 ? 4.0 : 1.6666666667;
            completed = float4(nativeApplyPressGlow(half4(completed), 0.0,
                pressWeight, gain));
            if (field.x > -7.0 * nativeOutputDensity) {
                float prD = -field.x;
                float2 prN = field.yz / max(length(field.yz), .0001);
                float prDs = clamp(abs(dot(prN, float2(0.70710678, 0.70710678))), 0.0, 1.0);
                float prSpec = 0.35 + 0.65 * (prDs * prDs);
                float prBand = smoothstep(2.2 * nativeOutputDensity, 0.0, prD) * smoothstep(-0.6, 0.45, prD);
                float prAlpha = clamp(prBand * prBand * prSpec * pressWeight * 0.32, 0.0, 0.26);
                completed = float4(float3(1.0) * prAlpha + completed.rgb * (1.0 - prAlpha),
                                   prAlpha + completed.a * (1.0 - prAlpha));
            }
        }
    }
)";

inline std::string composeCompletion(std::string_view sampling, bool useNormal, bool usePress, bool useHostColor) {
    using namespace glasmio;
    const std::string_view normalUniforms = useNormal ? kNormalUniforms : std::string_view{};
    const std::string_view pressUniforms = usePress ? kPressUniforms : std::string_view{};
    const std::string_view pressFunctions = usePress ? kNativePressGlowApplyFunctions : std::string_view{};
    const std::string_view pressCompletion = usePress ? kPressCompletion : std::string_view{};
    const std::initializer_list<std::string_view> parts{
        kGlassSdfShader,
        sampling,
        kNativeAtlasMaterialFunctions,
        kEndpoint.substr(0, kFillUniformsStart),
        kEndpoint.substr(kEndpointBodyStart),
        kNativeGlassEdgeFunctions,
        kNativeVibrantColorMatrixFunctions,
        kNativeGlassCompletionShaderPrefixBody,
        normalUniforms,
        pressUniforms,
        useHostColor ? kMiGlassColor : std::string_view{},
        useNormal ? kNormalField : kAnalyticField,
        pressFunctions,
        kCompletionBindings,
        useHostColor ? (useNormal ? "    result = applyMiGlassColor(result, true);\n"
                                  : "    result = applyMiGlassColor(result, false);\n") : "",
        kCompletionBindingsEnd,
        "half4 main(float2 coordinate) {\n",
        kCompletionShape,
        useHostColor ? kMiGlassBackdrop : std::string_view{},
        kCompletionOriginal,
        useNormal ? kClockCompletionCall : kCompletionCall,
        pressCompletion,
        useHostColor ? "    completed = finishMiGlassColor(completed, original);\n" : "",
        "    completed *= coverage;\n",
        kNativeGlassCompletionShaderSuffix,
    };
    std::size_t length = 0;
    for (const auto part : parts) {
        length += part.size();
    }
    std::string shader;
    shader.reserve(length);
    for (const auto part : parts) {
        shader.append(part);
    }
    return shader;
}

}  // namespace demo_material_detail

inline std::string demoMaterialShaderSource(bool colorManaged = false, bool useNormal = false,
                                            bool usePress = false, bool useHostColor = false) {
    const std::string_view sampling = colorManaged ? glasmio::kNativeRegularHardwareManagedSampling
                                                   : glasmio::kNativeRegularHardwareSdrSampling;
    return demo_material_detail::composeCompletion(sampling, useNormal, usePress, useHostColor);
}

}  // namespace hyperapple
