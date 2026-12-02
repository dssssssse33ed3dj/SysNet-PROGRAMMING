// Это реализация клиента. Для него необходимо:
// - создать файловый дескриптор сокета
// - подключиться по адресу и прикрепить подключение к сокету
// - читать/писать данные по сокету
#include "Socket.hpp"

int main() {
    SetConsoleOutputCP(CP_UTF8);

    Socket client;
    if (!client.connectTo("127.0.0.1", 54000)) {
        std::cout << "Ошибка подключения, код: " << WSAGetLastError() << "\n";
        return 1;
    }

    std::cout << client.receiveMsg() << "\n";

    std::string choice;
    std::cout << "Ваш ход (R - камень, S - ножницы, P - бумага): ";
    std::cin >> choice;

    client.sendMsg(choice);

    std::cout << "Ждем ход соперника...\n";
    std::cout << client.receiveMsg() << "\n";

    return 0;
}
