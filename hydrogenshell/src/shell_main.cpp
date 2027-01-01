// SPDX-License-Identifier: MIT
// HydrogenShell 4.5 — architectural entry point (NOT compiled in this phase).
// Next implementation milestone wires this model to wlroots/Wayland + HyprXGraphics.

#include "compositor_plan.hpp"
#include "shell_tokens.hpp"

#include <iostream>

int main() {
    const auto layout = hs45::shell::compute_layout(
        hs45::tokens::kRefWidth,
        hs45::tokens::kRefHeight,
        1.0f);

    std::cout << hs45::tokens::kShellName << " layout plan ready ("
              << hs45::tokens::kRefWidth << "x" << hs45::tokens::kRefHeight << ")\n"
              << "Topbar: " << layout.topbar.width << "x" << layout.topbar.height << "\n"
              << "Dock: " << layout.dock.width << "x" << layout.dock.height
              << " @ (" << layout.dock.x << ", " << layout.dock.y << ")\n"
              << "Workarea: " << layout.usable_workarea.width << "x"
              << layout.usable_workarea.height << "\n";
    return 0;
}
