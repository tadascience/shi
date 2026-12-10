cmake_minimum_required(VERSION 3.20)
project(shi LANGUAGES CXX)

include(GNUInstallDirs)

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
install(FILES cmake/shiConfig.cmake
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/shi")
