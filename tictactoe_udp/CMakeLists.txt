# Подпроект: крестики-нолики по UDP
project(tictactoe_udp)

add_executable(ttt_server
    server.cpp
)

add_executable(ttt_client
    client.cpp
)

# Клиенту нужен std::thread
find_package(Threads REQUIRED)
target_link_libraries(ttt_client PRIVATE Threads::Threads)