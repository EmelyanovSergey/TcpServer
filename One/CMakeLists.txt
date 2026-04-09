cmake_minimum_required(VERSION 3.10)
project(TcpServerOne)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Server main.cpp)

if(WIN32)
    target_link_libraries(Server ws2_32)
endif()
