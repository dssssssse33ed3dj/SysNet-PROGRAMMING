// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения
#include <network_common.hpp>
#include "serialized_data.hpp"

#include <iostream>
#include <fstream>
#include <cstring>

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    std::cout << std::unitbuf;

    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror(errno) << std::endl;
        return 1;
    }

    std::string address = "127.0.0.1";
    short port = 12345;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    int rv = bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    rv = listen(sock, 1);
    if (rv == -1)
    {
        std::cerr << "Error listening socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;

    socket_t client = accept(sock, nullptr, nullptr);
    if (client == INVALID_SOCKET)
    {
        std::cerr << "Error accepting client: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Client connected!" << std::endl;

    while (true)
    {
        try
        {
            Data data = Data::ReceiveFrom(client);

            // 1. Вывод в консоль
            std::cout << "\n" << data << std::endl;

            // 2. Вывод в файл tickets.txt
            std::ofstream outFile("tickets.txt", std::ios::app);
            if (outFile.is_open())
            {
                outFile << data << "\n\n";
            }
        }
        catch (const std::exception&)
        {
            std::cerr << "Client disconnected or error receiving data." << std::endl;
            break;
        }
    }

    close(client);
    close(sock);

    Cleanup();
    return 0;
}
