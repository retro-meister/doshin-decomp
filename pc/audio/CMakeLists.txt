set(MUSYX_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../libs/musyx")
file(GLOB RUNTIME CONFIGURE_DEPENDS "${MUSYX_ROOT}/src/runtime/*.c")
list(FILTER RUNTIME EXCLUDE REGEX "/(dsp_import|hw_dspctrl|hw_aramdma|hw_dolphin)\\.c$")
if (DOSHIN_VERSION STREQUAL "GKDP01")
  set(PATCH 3)
  set(DISC_DIR doshin)
else ()
  set(PATCH 1)
  set(DISC_DIR Doshin)
  list(FILTER RUNTIME EXCLUDE REGEX "/synth_vsamples\\.c$")
endif ()

add_library(doshin_audio STATIC ${RUNTIME} aram.c groups.c mixer.c output.c)
target_compile_definitions(doshin_audio PUBLIC TARGET_PC=1 ${DOSHIN_VERSION_DEFINE}
  MUSY_TARGET=0 MUSY_VERSION_MAJOR=1 MUSY_VERSION_MINOR=5 MUSY_VERSION_PATCH=${PATCH})
target_include_directories(doshin_audio PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${MUSYX_ROOT}/include"
  PRIVATE ../extern/aurora/include)
target_link_libraries(doshin_audio PRIVATE ${AURORA_SDL3_TARGET})
if (NOT MSVC)
  target_compile_options(doshin_audio PRIVATE -fsigned-char)
  target_link_libraries(doshin_audio PRIVATE m)
endif ()
target_link_libraries(doshin PRIVATE doshin_audio)

add_executable(audio_test test.c verify.c)
target_include_directories(audio_test PRIVATE ../extern/aurora/include)
target_link_libraries(audio_test PRIVATE doshin_audio ${AURORA_SDL3_TARGET})
target_compile_definitions(audio_test PRIVATE
  AUDIO_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/../../orig/${DOSHIN_VERSION}/disc/files/${DISC_DIR}/audio")
