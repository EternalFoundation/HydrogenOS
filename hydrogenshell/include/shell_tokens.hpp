// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string_view>

namespace hs45::tokens {

// Reference viewport: Full HD 1920x1080 (responsive scaling via scale_factor)
inline constexpr int32_t kRefWidth = 1920;
inline constexpr int32_t kRefHeight = 1080;

// Spacing scale (8px baseline grid)
inline constexpr int32_t kSpaceXS = 4;
inline constexpr int32_t kSpaceSM = 8;
inline constexpr int32_t kSpaceMD = 16;
inline constexpr int32_t kSpaceLG = 24;
inline constexpr int32_t kSpaceXL = 32;

// Radii
inline constexpr int32_t kRadiusWindow = 16;
inline constexpr int32_t kRadiusPanel = 18;
inline constexpr int32_t kRadiusButton = 10;
inline constexpr int32_t kRadiusPill = 999;

// Core surfaces (completely new design system for 4.5)
struct Palette {
    uint32_t bg_canvas;
    uint32_t bg_surface;
    uint32_t bg_surface_elevated;
    uint32_t fg_primary;
    uint32_t fg_muted;
    uint32_t accent;
    uint32_t border_subtle;
    uint32_t danger;
};

inline constexpr Palette kThemeObsidian{
    .bg_canvas = 0xFF0A0E14,
    .bg_surface = 0xD9121924,
    .bg_surface_elevated = 0xE61B2536,
    .fg_primary = 0xFFF2F6FC,
    .fg_muted = 0xFF93A4BD,
    .accent = 0xFF4CC2FF,
    .border_subtle = 0x26FFFFFF,
    .danger = 0xFFFF5C70,
};

inline constexpr Palette kThemeQuartz{
    .bg_canvas = 0xFFF3F6FA,
    .bg_surface = 0xE6FFFFFF,
    .bg_surface_elevated = 0xFFF8FAFC,
    .fg_primary = 0xFF101828,
    .fg_muted = 0xFF4E5D75,
    .accent = 0xFF0078D4,
    .border_subtle = 0x1F0F172A,
    .danger = 0xFFD92D20,
};

// Motion curves (cubic-bezier descriptors consumed by Wayland renderer)
struct CubicBezier {
    float x1, y1, x2, y2;
    uint32_t duration_ms;
};

inline constexpr CubicBezier kMotionWindowOpen{0.16f, 1.0f, 0.3f, 1.0f, 220};
inline constexpr CubicBezier kMotionPanelToggle{0.22f, 1.0f, 0.36f, 1.0f, 180};
inline constexpr CubicBezier kMotionDockHover{0.2f, 0.8f, 0.2f, 1.0f, 120};

inline constexpr std::string_view kShellName = "HydrogenShell 4.5";

}  // namespace hs45::tokens
