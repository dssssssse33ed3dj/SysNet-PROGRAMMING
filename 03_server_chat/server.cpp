// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения
#include <iostream>
#include <string>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>

void handleClient(SOCKET client_fd) { // работает в отдельном потоке для каждого клиента
    char buffer[1024] = {0};

    int name_bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    if (name_bytes <= 0) {
        closesocket(client_fd);
        return;
    }
    std::string nickname(buffer, name_bytes);
    std::cout << "[Сервер]: К чату присоединился " << nickname << "\n";

    while (true) {
        memset(buffer, 0, sizeof(buffer));
        int bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) {
            std::cout << "[Сервер]: " << nickname << " покинул чат.\n";
            break;
        }
        std::string msg(buffer, bytes);
        std::cout << "[" << nickname << "]: " << msg << "\n";
    }

    closesocket(client_fd);
}

int main() {
    SetConsoleOutputCP(CP_UTF8);

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET server_fd = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(54000);

    if (bind(server_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR ||
        listen(server_fd, SOMAXCONN) == SOCKET_ERROR) {
        std::cout << "Ошибка запуска сервера!\n";
        return 1;
    }

    std::cout << "Чат-сервер запущен на порту 54000 и ждёт пользователей\n";

    while (true) {
        SOCKET client_fd = accept(server_fd, nullptr, nullptr);
        if (client_fd != INVALID_SOCKET) {
            std::thread(handleClient, client_fd).detach();
        }
    }

    closesocket(server_fd);
    WSACleanup();
    return 0;
}