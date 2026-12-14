cmake_minimum_required(VERSION 3.25)
project(doshin LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Doshin requires a 64-bit toolchain")
endif ()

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
set(AURORA_ENABLE_TESTS OFF CACHE BOOL "")
add_subdirectory(extern/aurora EXCLUDE_FROM_ALL)
include(extern/aurora/cmake/AuroraCopyRuntimeDLLs.cmake)

if (MSVC)
  add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/Zc:__cplusplus>)
  add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
else ()
  add_compile_options(-fsigned-char)
endif ()

set(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")
file(GLOB GAME CONFIGURE_DEPENDS "${ROOT}/src/Kyojin/*.cpp")
file(GLOB_RECURSE PIPELINE CONFIGURE_DEPENDS "${ROOT}/libs/dolphin/src/charPipeline/*.c")
file(GLOB JPEG CONFIGURE_DEPENDS "${ROOT}/libs/libjpeg/src/*.c")
list(FILTER PIPELINE EXCLUDE REGEX "/skinning/(GQRSetup|SKNControl|SKNMath)\\.c$")
if (DOSHIN_VERSION STREQUAL "GKDJ01")
  list(FILTER GAME EXCLUDE REGEX "/msgdata(EU)?\\.cpp$")
endif ()

add_executable(doshin src/pc_main.c sdk/font.cpp sdk/input.cpp sdk/os.c sdk/stubs.c sdk/vi.c
  ${ROOT}/libs/dolphin/src/support/List.c ${ROOT}/libs/dolphin/src/support/Tree.c
  ${ROOT}/libs/dolphin/src/support/string.c ${GAME} ${PIPELINE} ${JPEG})
add_subdirectory(audio)
add_subdirectory(loaders)
target_precompile_headers(doshin PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:<cmath$<ANGLE-R>>")
target_include_directories(doshin PRIVATE sdk extern/aurora/include
  ${ROOT}/include ${ROOT}/libs/dolphin/include ${ROOT}/libs/libjpeg/include)
target_compile_definitions(doshin PRIVATE TARGET_PC=1 ${DOSHIN_VERSION_DEFINE} DOSHIN_VERSION="${DOSHIN_VERSION}"
  DOSHIN_DEFAULT_DVD="${ROOT}/orig/${DOSHIN_VERSION}/disc.rvz")
if (MSVC)
  target_compile_options(doshin PRIVATE /we4715 /we4716 $<$<COMPILE_LANGUAGE:CXX>:/Zc:strictStrings->)
else ()
  target_compile_options(doshin PRIVATE -Werror=return-type -Wno-write-strings)
endif ()
target_link_libraries(doshin PRIVATE aurora::core aurora::gx aurora::vi aurora::pad aurora::os
  aurora::main aurora::mtx aurora::dvd aurora::card aurora::thp)
aurora_copy_runtime_dlls(doshin)
