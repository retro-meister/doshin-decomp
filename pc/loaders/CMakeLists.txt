cmake_minimum_required(VERSION 3.25)
if (CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(doshin_loaders LANGUAGES C CXX)
endif ()

set(repo "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(dolphin "${repo}/libs/dolphin")
add_library(doshin_disc STATIC disc.cpp)
target_compile_features(doshin_disc PUBLIC cxx_std_20)
target_compile_definitions(doshin_disc PRIVATE TARGET_PC)
target_include_directories(doshin_disc PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_include_directories(doshin_disc PRIVATE ../extern/aurora/include "${dolphin}/include")
if (TARGET doshin)
  target_link_libraries(doshin PRIVATE doshin_disc)
endif ()

add_executable(disc_test test.cpp
  "${dolphin}/src/charPipeline/fileCache/fileCache.c"
  "${dolphin}/src/charPipeline/geoPalette/geoPalette.c"
  "${dolphin}/src/charPipeline/texPalette/texPalette.c"
  "${dolphin}/src/charPipeline/anim/animBank.c"
  "${dolphin}/src/support/List.c"
  "${dolphin}/src/support/string.c")
target_compile_definitions(disc_test PRIVATE TARGET_PC DOSHIN_ORIG="${repo}/orig")
target_include_directories(disc_test PRIVATE ../extern/aurora/include "${dolphin}/include" "${repo}/include")
target_link_libraries(disc_test PRIVATE doshin_disc)
