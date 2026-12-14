include(FetchContent)
FetchContent_Declare(libusb
  URL https://github.com/libusb/libusb/releases/download/v1.0.29/libusb-1.0.29.tar.bz2
  URL_HASH SHA256=5977fc950f8d1395ccea9bd48c06b3f808fd3c2c961b44b0c2e6e29fc3a70a85
  DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(libusb)

set(libusb_prefix "${CMAKE_BINARY_DIR}/libusb")
set(libusb_library "${libusb_prefix}/lib/libusb-1.0.a")
if (NOT EXISTS "${libusb_library}")
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_CURRENT_LIST_DIR}/libusb" -B "${CMAKE_BINARY_DIR}/libusb-build"
      -G "${CMAKE_GENERATOR}" -DCMAKE_BUILD_TYPE=Release "-DLIBUSB_SOURCE=${libusb_SOURCE_DIR}"
      "-DCMAKE_INSTALL_PREFIX=${libusb_prefix}" "-DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}"
      "-DCMAKE_OSX_DEPLOYMENT_TARGET=${CMAKE_OSX_DEPLOYMENT_TARGET}" "-DCMAKE_OSX_ARCHITECTURES=${CMAKE_OSX_ARCHITECTURES}"
    COMMAND_ERROR_IS_FATAL ANY)
  execute_process(COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}/libusb-build" --target install
    COMMAND_ERROR_IS_FATAL ANY)
endif ()

set(LibUSB_LIBRARY "${libusb_library}" CACHE FILEPATH "" FORCE)
set(LibUSB_INCLUDE_PATH "${libusb_prefix}/include/libusb-1.0" CACHE PATH "" FORCE)
set(LibUSB_LINK_LIBRARIES "-framework IOKit;-framework CoreFoundation;-framework Security;-lobjc" CACHE STRING "" FORCE)
set(SDL_HIDAPI_LIBUSB_SHARED OFF CACHE BOOL "" FORCE)
