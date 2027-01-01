cmake_minimum_required(VERSION 3.20)
project(hyweb VERSION 4.5.0 LANGUAGES CXX)

# SPDX-License-Identifier: MIT
# Real Chromium integration via CEF (Chromium Embedded Framework, BSD-3-Clause).
# Expects CEF_ROOT pointing to an extracted CEF binary distribution on the build host.

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT DEFINED CEF_ROOT)
    message(STATUS "CEF_ROOT not set — configure with -DCEF_ROOT=/path/to/cef_binary when authorized to build.")
endif()

add_executable(hyweb
    src/hyweb_cef_main.cpp
)

target_include_directories(hyweb PRIVATE include)
