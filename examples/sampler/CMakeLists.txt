# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20.0)

# APP_PLAIN=ON builds the ring buffer as an ordinary CMake library instead of a Zephyr module (chapter 9)
option(APP_PLAIN "ring buffer as a plain CMake target" OFF)
if(NOT APP_PLAIN AND NOT APP_PLAIN_NOLINK)
  # Our own Zephyr module lives inside this repository, so west cannot discover it.
  # Tell Zephyr about it BEFORE find_package(Zephyr), which is where modules are processed.
  list(APPEND ZEPHYR_EXTRA_MODULES ${CMAKE_CURRENT_SOURCE_DIR}/../../modules/ringbuf)
endif()

# Pulls in Zephyr's entire build system: board, toolchain, Kconfig, devicetree.
# There is no toolchain file to write; the board and ZEPHYR_TOOLCHAIN_VARIANT decide it.
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})

project(sampler LANGUAGES C)

# 'app' is a library target that Zephyr has already created; you only add to it.
target_sources(app PRIVATE
  src/main.c
  src/sampler.c)
target_include_directories(app PRIVATE src)

if(APP_PLAIN OR APP_PLAIN_NOLINK)
  set(RINGBUF_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../modules/ringbuf)
  add_library(ringbuf STATIC ${RINGBUF_DIR}/src/ringbuf.c)
  target_include_directories(ringbuf PUBLIC ${RINGBUF_DIR}/include)
  if(NOT APP_PLAIN_NOLINK)
    # REQUIRED: brings in Zephyr's -mcpu/-mfloat-abi, defines and include paths
    target_link_libraries(ringbuf PRIVATE zephyr_interface)
  endif()
  target_link_libraries(app PRIVATE ringbuf)
endif()
