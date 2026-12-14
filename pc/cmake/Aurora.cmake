find_package(Git REQUIRED)
set(aurora_source "${CMAKE_CURRENT_SOURCE_DIR}/extern/aurora")
set(aurora_patched "${CMAKE_CURRENT_BINARY_DIR}/patched/aurora")
file(GLOB patches CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/patches/aurora/*.patch")
file(GLOB_RECURSE aurora_files CONFIGURE_DEPENDS "${aurora_source}/*")
list(FILTER aurora_files EXCLUDE REGEX "/[.]git(/|$)")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${patches} ${aurora_files})
set(aurora_inputs "")
foreach (input IN LISTS patches aurora_files)
  file(SHA256 "${input}" hash)
  string(APPEND aurora_inputs "${input}:${hash}\n")
endforeach ()
string(SHA256 aurora_stamp "${aurora_inputs}")
if (NOT EXISTS "${aurora_patched}/.patched-${aurora_stamp}")
  file(REMOVE_RECURSE "${aurora_patched}")
  file(COPY "${aurora_source}" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/patched" PATTERN ".git" EXCLUDE)
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "GIT_CEILING_DIRECTORIES=${CMAKE_CURRENT_BINARY_DIR}/patched"
      "${GIT_EXECUTABLE}" apply --whitespace=nowarn ${patches}
    WORKING_DIRECTORY "${aurora_patched}"
    COMMAND_ERROR_IS_FATAL ANY)
  file(TOUCH "${aurora_patched}/.patched-${aurora_stamp}")
endif ()
add_subdirectory("${aurora_patched}" extern/aurora EXCLUDE_FROM_ALL)
