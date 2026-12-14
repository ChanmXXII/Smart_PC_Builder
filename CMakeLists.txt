cmake_minimum_required(VERSION 3.10)
project(smart_pc_architect CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(pc_architect
    src/main.cpp
    src/components.cpp
    src/database.cpp
    src/compatibility.cpp
    src/recommender.cpp
    src/report.cpp)

# Put the program in build/ so the app finds it on every OS.
set_target_properties(pc_architect PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR}/build)
