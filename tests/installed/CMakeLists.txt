cmake_minimum_required(VERSION 3.20)
project(shi_installed_headers LANGUAGES CXX)

find_package(shi CONFIG REQUIRED)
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
