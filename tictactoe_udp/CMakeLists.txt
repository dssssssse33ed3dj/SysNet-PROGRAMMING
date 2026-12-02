cmake_minimum_required(VERSION 3.10)
project(tictactoe_udp)

set(CMAKE_CXX_STANDARD 17)

add_executable(tictactoe_server server.cpp)
add_executable(tictactoe_client client.cpp)

if(WIN32)
    target_link_libraries(tictactoe_server ws2_32)
    target_link_libraries(tictactoe_client ws2_32)
endif()
