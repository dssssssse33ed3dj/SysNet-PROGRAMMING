// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения

#include "TcpSocket.hpp"

int main() {
    SetConsoleOutputCP(CP_UTF8);

    TcpServer server;
    if (!server.bindAndListen(54000)) {
        std::cout << "Ошибка запуска сервера!\n";
        return 1;
    }
    std::cout << "Сервер ждет клиента\n";

    TcpSocket client = server.acceptClient();
    std::cout << "Клиент написал: " << client.receiveString() << "\n";
    client.sendData("Привет от TcpServer!");

    return 0;
}