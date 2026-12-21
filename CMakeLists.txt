cmake_minimum_required(VERSION 3.16)

# compiler
set(CMAKE_CXX_COMPILER "clang++")
set(CMAKE_C_COMPILER "clang")

set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for lsp

# project
set(PROJECT_VERSION "0.0.0")
set(PROJECT "app")
project(${PROJECT} VERSION ${PROJECT_VERSION})

# source path
set(SOURCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/src")

file(GLOB_RECURSE SOURCE_LIST CONFIGURE_DEPENDS
    "${SOURCE_PATH}/*.cpp"
)


# exeute build
add_executable(${PROJECT} ${SOURCE_LIST})

# compiler options
set_source_files_properties(${SOURCE_LIST} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wshadow")

target_include_directories(${PROJECT} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/external")

# precompile headers
target_precompile_headers(${PROJECT} PRIVATE

    <glm/glm.hpp>
    <vector>
    <variant>
    <iostream>
    <memory>
)


# added
target_link_libraries(${PROJECT} PRIVATE "box2d")
target_link_libraries(${PROJECT} PRIVATE "raylib")

# required
target_link_libraries(${PROJECT} PRIVATE "GL")
target_link_libraries(${PROJECT} PRIVATE "m")
target_link_libraries(${PROJECT} PRIVATE "pthread")
target_link_libraries(${PROJECT} PRIVATE "dl")
target_link_libraries(${PROJECT} PRIVATE "rt")

# display server
target_link_libraries(${PROJECT} PRIVATE "X11")
target_link_libraries(${PROJECT} PRIVATE "wayland-client")
