cmake_minimum_required(VERSION 3.16)
project(lab7 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(udp_server udp_server.cpp)
add_executable(udp_client udp_client.cpp)
add_executable(tcp_server tcp_server.cpp)
add_executable(tcp_client tcp_client.cpp)