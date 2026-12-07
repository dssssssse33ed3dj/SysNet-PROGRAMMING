#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>

std::atomic<bool> is_running(true);

void receiveMessages(SOCKET server_socket) {
    char buffer[1024];
    while (is_running) {
        int bytes_received = recv(server_socket, buffer, sizeof(buffer) - 1, 0);
        if (bytes_received <= 0) {
            if (is_running) {
                std::cout << "\n[Соединение с сервером потеряно]" << std::endl;
                is_running = false;
            }
            break;
        }
        buffer[bytes_received] = '\0';
        std::cout << "\r" << buffer << "\n> " << std::flush;
    }
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Ошибка WSAStartup" << std::endl;
        return 1;
    }

    SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == INVALID_SOCKET) {
        std::cerr << "Ошибка создания сокета" << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(client_socket, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        std::cerr << "Не удалось подключиться к серверу" << std::endl;
        closesocket(client_socket);
        WSACleanup();
        return 1;
    }

    std::string nickname;
    std::cout << "Введите ваш никнейм: ";
    std::getline(std::cin, nickname);


    send(client_socket, nickname.c_str(), static_cast<int>(nickname.size()), 0);

    std::cout << "Вы вошли в чат! Для выхода введите /exit\n";

    std::thread recv_thread(receiveMessages, client_socket);

    std::string message;
    while (is_running) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, message)) {
            break;
        }

        if (message == "/exit") {
            is_running = false;
            break;
        }

        if (!message.empty()) {
            send(client_socket, message.c_str(), static_cast<int>(message.size()), 0);
        }
    }
    shutdown(client_socket, SD_BOTH);
    closesocket(client_socket);

    if (recv_thread.joinable()) {
        recv_thread.join();
    }

    WSACleanup();
    return 0;
}
