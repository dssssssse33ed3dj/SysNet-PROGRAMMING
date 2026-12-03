// Это реализация клиента. Для него необходимо:
// - создать файловый дескриптор сокета
// - подключиться по адресу и прикрепить подключение к сокету
// - читать/писать данные по сокету

#include "TcpSocket.hpp"

int main() {
    SetConsoleOutputCP(CP_UTF8);

    TcpClient client;
    if (client.connectTo("127.0.0.1", 54000)) {
        client.sendData("Привет от TcpClient!");
        std::cout << "Ответ: " << client.receiveString() << "\n";
    }
    return 0;
}