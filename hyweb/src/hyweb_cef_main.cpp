// SPDX-License-Identifier: MIT
// HyWeb 4.5 — CEF / Chromium integration entry point.
// NOTE: This file is intentionally structured as an integration harness pending
// upstream CEF headers (include/cef_app.h, include/cef_browser.h) on the build host.
// It is NOT a fake HTML parser and is NOT compiled in this phase.

#include "hyweb_browser.hpp"

#include <iostream>

int main() {
    hyweb::BrowserConfig cfg;
    cfg.user_data_dir = "~/.config/hydrogenos/hyweb/profile";
    cfg.cache_dir = "~/.cache/hydrogenos/hyweb";

    std::cout << "HyWeb 4.5 (Chromium/CEF target)\n"
              << "Profile: " << cfg.user_data_dir << "\n"
              << "Wayland Ozone: " << (cfg.enable_wayland_ozone ? "enabled" : "disabled") << "\n"
              << "GPU Acceleration: " << (cfg.enable_gpu_acceleration ? "enabled" : "disabled") << "\n";
    return 0;
}
