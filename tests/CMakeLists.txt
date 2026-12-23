# NEXUSWAVE-NODE-RDS host tests: the hardware-independent core, built with any C++17 compiler.
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>. GPL-3.0-or-later.
cmake_minimum_required(VERSION 3.16)
project(nexuswave_node_rds_host_tests CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic -Werror)

add_executable(test_core test_core.cpp)
add_executable(test_group test_group.cpp)
add_executable(test_edges test_edges.cpp)

enable_testing()
add_test(NAME core COMMAND test_core)
add_test(NAME group COMMAND test_group)
add_test(NAME edges COMMAND test_edges)

# The common base (copied from NEXUSWAVE-FIRMWARE, see firmware_base.lock) on a simulated node.
add_executable(test_basics test_basics.cpp)
target_include_directories(test_basics PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../core/base")
add_test(NAME basics COMMAND test_basics)
