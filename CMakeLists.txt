cmake_minimum_required(VERSION 3.16)
project(SelfDrivingSimulator C)
set(CMAKE_C_STANDARD 99)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Prefer installed raylib; fallback to FetchContent if not found.
find_package(raylib CONFIG QUIET)
if (NOT raylib_FOUND)
    message(STATUS "raylib not found via find_package; using FetchContent to download raylib.")
    include(FetchContent)
    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG        master
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(SelfDrivingSimulator main.c)

target_link_libraries(SelfDrivingSimulator PRIVATE raylib)

if (UNIX AND NOT APPLE)
    target_link_libraries(SelfDrivingSimulator PRIVATE m pthread dl rt)
endif()

set_target_properties(SelfDrivingSimulator PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
