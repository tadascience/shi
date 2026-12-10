cmake_minimum_required(VERSION 3.20)
# Mirrors the version of tada.shi, which distributes the same headers.
project(shi VERSION 0.0.0.9000 LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

option(SHI_INSTALL_TOOLS "Install the standalone shi maintainer command" OFF)
if(SHI_INSTALL_TOOLS)
    install(PROGRAMS tools/shi DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()

add_library(shi INTERFACE)
add_library(tada::shi ALIAS shi)
target_compile_features(shi INTERFACE cxx_std_20)
target_include_directories(shi INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)

install(DIRECTORY include/ DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(TARGETS shi EXPORT shiTargets)
install(EXPORT shiTargets NAMESPACE tada::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/shi")
# Before 1.0, a minor release may break compatibility.
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/shiConfigVersion.cmake"
    COMPATIBILITY SameMinorVersion
    ARCH_INDEPENDENT)
install(FILES cmake/shiConfig.cmake
    "${CMAKE_CURRENT_BINARY_DIR}/shiConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/shi")
