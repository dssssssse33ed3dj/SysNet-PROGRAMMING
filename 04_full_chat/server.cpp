#include <iostream>
#include <vector>
#include <string>
#include <thread>
#include <mutex>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>

std::vector<SOCKET> clients;
std::mutex clients_mutex;

void broadcastMessage(const std::string& message, SOCKET sender_socket) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    for (SOCKET client_sock : clients) {
        if (client_sock != sender_socket) {
            send(client_sock, message.c_str(), static_cast<int>(message.size()), 0);
        }
    }
}


void removeClient(SOCKET client_socket) {
    std::lock_guard<std::mutex> lock(clients_mutex);
    clients.erase(std::remove(clients.begin(), clients.end(), client_socket), clients.end());
}

void handleClient(SOCKET client_socket) {
    char buffer[1024];

    // получаем ник клиента
    int bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
    if (bytes_received <= 0) {
        removeClient(client_socket);
        closesocket(client_socket);
        return;
    }
    buffer[bytes_received] = '\0';
    std::string nickname = buffer;

    std::string join_msg = "[Сервер]: " + nickname + " присоединился к чату.";
    std::cout << join_msg << std::endl;
    broadcastMessage(join_msg, client_socket);

    // 2. В бесконечном цикле принимаем сообщения от клиента
    while (true) {
        bytes_received = recv(client_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) {
            // Клиент отключился
            std::string leave_msg = "[Сервер]: " + nickname + " покинул чат.";
            std::cout << leave_msg << std::endl;
            removeClient(client_socket);
            broadcastMessage(leave_msg, client_socket);
            closesocket(client_socket);
            break;
        }

        buffer[bytes_received] = '\0';
        std::string full_message = nickname + ": " + buffer;

        // Выводим на сервере и рассылаем остальным клиентам
        std::cout << full_message << std::endl;
        broadcastMessage(full_message, client_socket);
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Ошибка WSAStartup" << std::endl;
        return 1;
    }

    SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == INVALID_SOCKET) {
        std::cerr << "Ошибка создания сокета" << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(54000);

    if (bind(server_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Ошибка bind" << std::endl;
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    if (listen(server_socket, SOMAXCONN) == SOCKET_ERROR) {
        std::cerr << "Ошибка listen" << std::endl;
        closesocket(server_socket);
        WSACleanup();
        return 1;
    }

    std::cout << "Сервер чата запущен на порту 54000..." << std::endl;

    while (true) {
        SOCKET client_socket = accept(server_socket, nullptr, nullptr);
        if (client_socket == INVALID_SOCKET) {
            continue;
        }

        // Добавляем дескриптор нового клиента в общий список
        {
            std::lock_guard<std::mutex> lock(clients_mutex);
            clients.push_back(client_socket);
        }

        // Запускаем поток для работы с клиентом
        std::thread(handleClient, client_socket).detach();
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}
