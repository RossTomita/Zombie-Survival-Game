cmake_minimum_required(VERSION 3.16)
project(Forest_walk)

set(CMAKE_CXX_STANDARD 20)

# Find SDL2 (adjust this if you're using a non-standard install)
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})

add_executable(Forest_walk main.cpp)

target_link_libraries(Forest_walk ${SDL2_LIBRARIES})