cmake_minimum_required(VERSION 3.25)
project(libusb LANGUAGES C)

set(src "${LIBUSB_SOURCE}/libusb")
add_library(usb-1.0 STATIC
  ${src}/core.c ${src}/descriptor.c ${src}/hotplug.c ${src}/io.c ${src}/strerror.c ${src}/sync.c
  ${src}/os/darwin_usb.c ${src}/os/events_posix.c ${src}/os/threads_posix.c)
target_include_directories(usb-1.0 PRIVATE "${LIBUSB_SOURCE}/Xcode" "${src}" "${src}/os")
target_compile_options(usb-1.0 PRIVATE -w)
install(TARGETS usb-1.0 ARCHIVE DESTINATION lib)
install(FILES "${src}/libusb.h" DESTINATION include/libusb-1.0)
