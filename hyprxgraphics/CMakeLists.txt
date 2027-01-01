cmake_minimum_required(VERSION 3.20)
project(hyprxgraphics VERSION 4.5.0 LANGUAGES C)

# SPDX-License-Identifier: MIT
# Integrates with upstream libdrm, Mesa (GBM/EGL), Vulkan loader, and Wayland.
# Does NOT duplicate Linux kernel DRM/KMS drivers.

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBDRM REQUIRED libdrm)
pkg_check_modules(GBM REQUIRED gbm)
pkg_check_modules(EGL REQUIRED egl)

add_library(hyprxgraphics STATIC
    src/hyprx_drm.c
)

target_include_directories(hyprxgraphics
    PUBLIC include
    PRIVATE ${LIBDRM_INCLUDE_DIRS} ${GBM_INCLUDE_DIRS} ${EGL_INCLUDE_DIRS}
)

target_link_libraries(hyprxgraphics
    PUBLIC ${LIBDRM_LIBRARIES} ${GBM_LIBRARIES} ${EGL_LIBRARIES}
)

set_target_properties(hyprxgraphics PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)
