cmake_minimum_required(VERSION 3.20)
project(semester_planner LANGUAGES CXX)

add_executable(semester_planner
    src/main.cpp
    src/console.cpp
    src/event.cpp
    src/file_storage.cpp
    src/planner.cpp
)
if(WIN32)
    target_sources(semester_planner PRIVATE src/file_lock_windows.cpp)
else()
    target_sources(semester_planner PRIVATE src/file_lock_posix.cpp)
endif()

target_compile_features(semester_planner PRIVATE cxx_std_20)
set_target_properties(semester_planner PROPERTIES CXX_EXTENSIONS OFF)
if(MSVC)
    target_compile_options(semester_planner PRIVATE /W4 /utf-8 /permissive-)
else()
    target_compile_options(semester_planner PRIVATE -Wall -Wextra -Wpedantic)
endif()
