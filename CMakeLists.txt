cmake_minimum_required(VERSION 3.20)

project(SystemsRealTime LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_compile_options(-Wall -Wextra -pthread)
add_link_options(-pthread)

add_subdirectory(lab1)
add_subdirectory(lab2)
add_subdirectory(lab3)
add_subdirectory(lab4)
add_subdirectory(lab6)
add_subdirectory(lab7)
add_subdirectory(lab8)