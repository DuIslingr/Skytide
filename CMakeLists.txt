# SPDX-License-Identifier: GPL-3.0-or-later
# Xenoblade Chronicles 2 on Meridian. scripts/link.sh runs this after the game's own code was translated and compiled (build/lib).
cmake_minimum_required(VERSION 3.25)
project(xc2_port C CXX)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
set(MERIDIAN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/meridian" CACHE PATH "The Meridian repository")
set(GAME_LIBRARIES "${CMAKE_CURRENT_SOURCE_DIR}/build/lib" CACHE PATH "The folder of nxmod_*.a that scripts/compile.sh made")
set(GAME_EXEFS "${CMAKE_CURRENT_SOURCE_DIR}/dump/exefs" CACHE PATH "Where the program looks for the game's modules without --exefs")
add_subdirectory("${MERIDIAN_DIR}" meridian)
nxrt_add_game(xc2_boot NO_MAIN LIBRARIES "${GAME_LIBRARIES}"
  SOURCES src/xc2_boot.cpp src/xc2ns2/xc2ns2_game.cpp src/x2_opus301.cpp src/x2_audio301.cpp)
target_include_directories(xc2_boot PRIVATE src)
target_compile_definitions(xc2_boot PRIVATE XC2_DEFAULT_EXEFS="${GAME_EXEFS}" UNICODE _UNICODE XC2_MODULES_7)
target_compile_options(xc2_boot PRIVATE -w)
target_link_libraries(xc2_boot PRIVATE nxrt_monolith)
