# libsoftfp.a: the GCC soft-float runtime and TC32 integer helpers.
#
# On its own:   cmake -G Ninja -S . -B build/cmake && cmake --build build/cmake
# Inside a parent project, which sets TC32_COMMON_DIR before add_subdirectory().
cmake_minimum_required(VERSION 3.20)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  # Built on its own: the build kit comes from the submodule in deps/.
  if(NOT DEFINED TC32_COMMON_DIR)
    set(TC32_COMMON_DIR "${CMAKE_CURRENT_LIST_DIR}/deps/tc32-common")
  endif()
  if(NOT EXISTS "${TC32_COMMON_DIR}/cmake/tc32-toolchain.cmake")
    message(FATAL_ERROR "${TC32_COMMON_DIR} is empty: run `git submodule update --init`.")
  endif()
  set(CMAKE_TOOLCHAIN_FILE "${TC32_COMMON_DIR}/cmake/tc32-toolchain.cmake")
endif()
project(libsoftfp C)
include("${TC32_COMMON_DIR}/cmake/tc32-common.cmake")

file(GLOB _sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/src/*.c")
tc32_library(libsoftfp libsoftfp
  SOURCES ${_sources}
  INCLUDES include
  PUBLIC_INCLUDES "${CMAKE_CURRENT_LIST_DIR}/include")
