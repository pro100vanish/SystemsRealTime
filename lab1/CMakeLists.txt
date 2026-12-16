cmake_minimum_required(VERSION 3.20)
project(lab1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(-Wall -Wextra -pthread)
add_link_options(-pthread)

add_executable(task1_1 task1_1.cpp)
add_executable(task1_2 task1_2.cpp)
add_executable(task1_3 task1_3.cpp)