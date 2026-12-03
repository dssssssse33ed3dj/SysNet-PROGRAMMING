// Это реализация клиента. Для него необходимо:
// - создать файловый дескриптор сокета
// - подключиться по адресу и прикрепить подключение к сокету
// - читать/писать данные по сокету


#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54000);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        std::cout << "Не удалось подключиться к серверу!\n";
        return 1;
    }

    std::string nickname;
    std::cout << "Введите ваш никнейм: ";
    std::getline(std::cin, nickname);
    send(sock, nickname.c_str(), (int)nickname.size(), 0);

    std::cout << "Вы вошли в чат! Пишите сообщения (для выхода введите exit):\n";

    std::string msg;
    while (true) {
        std::getline(std::cin, msg);
        if (msg == "exit") break;
        if (!msg.empty()) {
            send(sock, msg.c_str(), (int)msg.size(), 0);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}