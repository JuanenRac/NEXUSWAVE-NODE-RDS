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

# Every group against the field layout of the standard, the settings and the scheduler. The same vector file is read
# by the tests of NEXUSWAVE-STUDIO.
add_executable(test_rds_full test_rds_full.cpp)
target_compile_definitions(test_rds_full PRIVATE RDS_VECTOR_FILE="${CMAKE_CURRENT_SOURCE_DIR}/vectors/station.rds")
add_test(NAME rds_full COMMAND test_rds_full)

# The order of the server that brings new settings, on a simulated node.
add_executable(test_rds_order test_rds_order.cpp)
target_compile_definitions(test_rds_order PRIVATE RDS_VECTOR_FILE="${CMAKE_CURRENT_SOURCE_DIR}/vectors/station.rds")
add_test(NAME rds_order COMMAND test_rds_order)

# The common base (copied from NEXUSWAVE-FIRMWARE, see firmware_base.lock) on a simulated node.
add_executable(test_basics test_basics.cpp)
target_include_directories(test_basics PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../core/base")
add_test(NAME basics COMMAND test_basics)

# The RadioText sources (parsers, filters, template, turns) with a stand-in for the network.
add_executable(test_rds_sources test_rds_sources.cpp)
add_test(NAME rds_sources COMMAND test_rds_sources)

# The additional carriers, generated and received in floating point.
add_executable(test_rds2 test_rds2.cpp)
add_test(NAME rds2 COMMAND test_rds2)

# The TCP inputs over the loopback of this computer (BSD sockets, as lwIP on the chip).
if(UNIX)
  add_executable(test_rds_inputs test_rds_inputs.cpp)
  add_test(NAME rds_inputs COMMAND test_rds_inputs)
  add_executable(test_rds_sources_net test_rds_sources_net.cpp)
  add_test(NAME rds_sources_net COMMAND test_rds_sources_net)
endif()
