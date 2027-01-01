// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace hs45::shell {

enum class SurfaceRole {
    Topbar,
    Dock,
    AppMenu,
    NotificationCenter,
    QuickSettings,
    ApplicationWindow,
    OverlayModal,
};

enum class ThemeMode {
    ObsidianDark,
    QuartzLight,
    FollowSystem,
};

struct Rect {
    int32_t x = 0;
    int32_t y = 0;
    int32_t width = 0;
    int32_t height = 0;
};

struct WindowState {
    uint64_t id = 0;
    std::string app_id;
    std::string title;
    Rect geometry;
    bool focused = false;
    bool maximized = false;
    bool minimized = false;
    uint32_t workspace_index = 0;
};

struct NotificationItem {
    uint64_t id = 0;
    std::string source_app;
    std::string summary;
    std::string body;
    bool read = false;
};

struct QuickSettingsState {
    bool wifi_enabled = true;
    bool bluetooth_enabled = false;
    bool do_not_disturb = false;
    uint8_t brightness_pct = 80;
    uint8_t volume_pct = 65;
    ThemeMode theme = ThemeMode::ObsidianDark;
};

struct ShellLayoutMetrics {
    Rect topbar;
    Rect dock;
    Rect usable_workarea;
    float scale_factor = 1.0f;
};

inline ShellLayoutMetrics compute_layout(int32_t vp_w, int32_t vp_h, float scale) {
    const int32_t topbar_h = static_cast<int32_t>(40 * scale);
    const int32_t dock_h = static_cast<int32_t>(68 * scale);
    const int32_t dock_margin = static_cast<int32_t>(12 * scale);
    const int32_t dock_w = (vp_w * 56) / 100;

    return ShellLayoutMetrics{
        .topbar = {0, 0, vp_w, topbar_h},
        .dock = {(vp_w - dock_w) / 2, vp_h - dock_h - dock_margin, dock_w, dock_h},
        .usable_workarea = {0, topbar_h, vp_w, vp_h - topbar_h - dock_h - dock_margin * 2},
        .scale_factor = scale,
    };
}

}  // namespace hs45::shell
