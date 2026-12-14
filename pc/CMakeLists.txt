cmake_minimum_required(VERSION 3.25)
project(doshin LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(DOSHIN_VERSION "GKDP01" CACHE STRING "Game version to build (GKDP01 or GKDJ01)")
set_property(CACHE DOSHIN_VERSION PROPERTY STRINGS GKDP01 GKDJ01)
if (DOSHIN_VERSION STREQUAL "GKDP01")
  set(DOSHIN_VERSION_DEFINE VERSION_PAL)
elseif (DOSHIN_VERSION STREQUAL "GKDJ01")
  set(DOSHIN_VERSION_DEFINE VERSION_JP)
else ()
  message(FATAL_ERROR "Unknown DOSHIN_VERSION ${DOSHIN_VERSION}")
endif ()

set(AURORA_ENABLE_DVD ON CACHE BOOL "" FORCE)
set(AURORA_ENABLE_CARD ON CACHE BOOL "" FORCE)
add_subdirectory(extern/aurora EXCLUDE_FROM_ALL)

add_executable(doshin src/pc_main.c)
target_compile_definitions(doshin PRIVATE TARGET_PC ${DOSHIN_VERSION_DEFINE})
target_link_libraries(doshin PRIVATE aurora::core aurora::gx aurora::vi aurora::pad aurora::os aurora::main)
