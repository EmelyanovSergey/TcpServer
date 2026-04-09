cmake_minimum_required(VERSION 3.10)
project(TcpServerMany)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ServerMT main.cpp)

if(WIN32)
    target_link_libraries(ServerMT ws2_32)
endif()
