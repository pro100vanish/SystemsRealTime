cmake_minimum_required(VERSION 3.16)
project(lab8 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(lab8 lab8.cpp)
target_link_libraries(lab8 PRIVATE Threads::Threads)