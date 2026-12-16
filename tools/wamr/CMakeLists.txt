# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#
# Builds WAMR, the WebAssembly runtime, for this computer, so that host tests run games on the
# runtime the knob has. tools/test runs this once and keeps the library. The source is the copy
# ESP-IDF fetched for Knob OS, and the options are the ones os/sdkconfig.defaults gives the knob.
cmake_minimum_required(VERSION 3.16)
project(wamr-host C ASM)

string(TOLOWER ${CMAKE_HOST_SYSTEM_NAME} WAMR_BUILD_PLATFORM)
if(CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(arm64|aarch64)")
  set(WAMR_BUILD_TARGET "AARCH64")
else()
  set(WAMR_BUILD_TARGET "X86_64")
endif()
set(CMAKE_BUILD_TYPE Release)
set(WAMR_BUILD_INTERP 1)
set(WAMR_BUILD_FAST_INTERP 0)
set(WAMR_BUILD_AOT 0)
set(WAMR_BUILD_JIT 0)
set(WAMR_BUILD_LIBC_BUILTIN 1)
set(WAMR_BUILD_LIBC_WASI 0)
set(WAMR_BUILD_LIB_PTHREAD 0)
set(WAMR_BUILD_REF_TYPES 1)
set(WAMR_BUILD_SIMD 0)

set(WAMR_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}/../../os/managed_components/espressif__wasm-micro-runtime)
include(${WAMR_ROOT_DIR}/build-scripts/runtime_lib.cmake)
add_library(iwasm STATIC ${WAMR_RUNTIME_LIB_SOURCE})
