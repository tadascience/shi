cmake_minimum_required(VERSION 3.20)
project(shi_installed_headers LANGUAGES CXX)

# SHI_EXPECTED_VERSION, the version of tada.shi, checks that both
# distributions of the headers carry the same version.
if(SHI_EXPECTED_VERSION)
    find_package(shi "${SHI_EXPECTED_VERSION}" EXACT CONFIG REQUIRED)
else()
    find_package(shi CONFIG REQUIRED)
endif()
message(STATUS "Found shi ${shi_VERSION}")
foreach(header IN ITEMS sexp logical integer numeric vector conversion external_args registration all)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/${header}.cpp"
        CONTENT "#include <tada/shi/${header}>\n")
    add_library("${header}_header" OBJECT
        "${CMAKE_CURRENT_BINARY_DIR}/${header}.cpp")
    target_include_directories("${header}_header" PRIVATE "${R_INCLUDE_DIR}")
    target_compile_definitions("${header}_header" PRIVATE R_NO_REMAP)
    target_link_libraries("${header}_header" PRIVATE tada::shi)
endforeach()

add_library(concepts OBJECT concepts.cpp)
target_include_directories(concepts PRIVATE "${R_INCLUDE_DIR}")
target_compile_definitions(concepts PRIVATE R_NO_REMAP)
target_link_libraries(concepts PRIVATE tada::shi)

# Signatures registration accepts.
add_library(registration OBJECT registration.cpp)
target_include_directories(registration PRIVATE "${R_INCLUDE_DIR}")
target_compile_definitions(registration PRIVATE R_NO_REMAP)
target_link_libraries(registration PRIVATE tada::shi)

# Signatures and names registration rejects. Each file must fail to compile
# with the diagnostic named on its first line, "// expect: <regex>", so that
# it does not pass by failing for an unrelated reason.
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
file(GLOB compile_fail_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/compile-fail/*.cpp")
foreach(source IN LISTS compile_fail_sources)
    get_filename_component(name "${source}" NAME_WE)
    file(STRINGS "${source}" expect LIMIT_COUNT 1 REGEX "^// expect: ")
    string(REGEX REPLACE "^// expect: " "" expect "${expect}")
    if(expect STREQUAL "")
        message(FATAL_ERROR "compile-fail/${name}.cpp: missing // expect: line")
    endif()
    try_compile(compiled "${CMAKE_CURRENT_BINARY_DIR}/compile-fail/${name}" "${source}"
        CMAKE_FLAGS "-DINCLUDE_DIRECTORIES=${R_INCLUDE_DIR}"
        COMPILE_DEFINITIONS -DR_NO_REMAP
        LINK_LIBRARIES tada::shi
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        OUTPUT_VARIABLE output)
    if(compiled)
        message(FATAL_ERROR "compile-fail/${name}.cpp compiled, but must not")
    endif()
    if(NOT output MATCHES "${expect}")
        message(FATAL_ERROR
            "compile-fail/${name}.cpp failed without the expected diagnostic "
            "\"${expect}\":\n${output}")
    endif()
    message(STATUS "compile-fail/${name}.cpp: rejected as expected")
endforeach()
