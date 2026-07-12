cmake_minimum_required(VERSION 3.18)
project(Trescone VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Tango REQUIRED)          # imported target Tango::Tango (deps + C++17 transitive)

# The two surviving translation units; the templates stay header-only.
add_library(trescone SHARED
  trescone/device.cpp
  trescone/real_main.cpp)
add_library(Trescone::trescone ALIAS trescone)

target_compile_features(trescone PUBLIC cxx_std_17)
target_link_libraries(trescone PUBLIC Tango::Tango)
target_include_directories(trescone PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/trescone-1.0>)

set_target_properties(trescone PROPERTIES VERSION 1.0.0 SOVERSION 1)

# --- install ---
install(TARGETS trescone EXPORT TresconeTargets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})

install(FILES
    trescone/deviceclass.h trescone/device.h trescone/real_main.h
    trescone/attribute.h trescone/command.h trescone/logging.h
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/trescone-1.0/trescone)

install(EXPORT TresconeTargets NAMESPACE Trescone::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Trescone)
configure_package_config_file(configure/TresconeConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/TresconeConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Trescone)
write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/TresconeConfigVersion.cmake
  COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/TresconeConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/TresconeConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/Trescone)

# pkg-config legacy consumers
configure_file(trescone.pc.cmake trescone-1.0.pc @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/trescone-1.0.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
