// Это реализация клиента. Для него необходимо:
// - создать файловый дескриптор сокета
// - подключиться по адресу и прикрепить подключение к сокету
// - читать/писать данные по сокету

#include "Socket.hpp"

int main() {
    SetConsoleOutputCP(CP_UTF8);

    Socket client;
    if (client.connectTo("127.0.0.1", 8080)) {
        client.sendMsg("Привет, сервер!");
        std::cout << "Ответ сервера: " << client.receiveMsg() << "\n";
    } else {
        std::cout << "Не удалось подключиться к серверу!\n";
    }
    return 0;
}