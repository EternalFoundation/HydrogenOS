cmake_minimum_required(VERSION 3.20)
project(hydrogenshell VERSION 4.5.0 LANGUAGES CXX)

# SPDX-License-Identifier: MIT
# Brand-new HydrogenShell 4.5 architecture (no layout reused from 0.3/0.4).

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(hydrogenshell
    src/shell_main.cpp
)

target_include_directories(hydrogenshell PRIVATE include)
