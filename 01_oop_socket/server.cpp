// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения

#include "Socket.hpp"

int main() {
    SetConsoleOutputCP(CP_UTF8);

    Socket server;
    if (!server.bindAndListen(8080)) {
        std::cout << "Ошибка запуска сервера!\n";
        return 1;
    }
    std::cout << "Сервер запущен и ждет клиента на порту 8080\n";

    Socket client(server.acceptClient());
    std::cout << "Клиент подключился! Получено: " << client.receiveMsg() << "\n";
    client.sendMsg("Привет от сервера!");

    return 0;
}