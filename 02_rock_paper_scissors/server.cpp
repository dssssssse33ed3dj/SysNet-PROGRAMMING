// Это реализация сервера. Для него необходимо:
// - создать файловый дескриптор сокета
// - закрепить сетевой адрес за сокетом
// - начать прослушивание сокета
// - принять соединение
// - читать/писать данные по сокету принятного соединения

#include "Socket.hpp"
#include <cctype> 

int main() {
    SetConsoleOutputCP(CP_UTF8);

    Socket server;
    if (!server.bindAndListen(54000)) {
        std::cout << "Ошибка запуска сервера!\n";
        return 1;
    }

    std::cout << "Ждем Игрока 1...\n";
    Socket player1(server.acceptClient());
    player1.sendMsg("Вы Игрок 1. Ожидаем второго игрока...");

    std::cout << "Ждем Игрока 2...\n";
    Socket player2(server.acceptClient());
    player2.sendMsg("Вы Игрок 2. Оба игрока в сборе!");

    // Получаем ходы
    std::string move1 = player1.receiveMsg();
    std::string move2 = player2.receiveMsg();

    // Приводим первую букву к верхнему регистру 
    char m1 = move1.empty() ? '?' : std::toupper(move1[0]);
    char m2 = move2.empty() ? '?' : std::toupper(move2[0]);

    std::cout << "Игрок 1 выбрал: " << m1 << " | Игрок 2 выбрал: " << m2 << "\n";

    std::string res1, res2;
    if ((m1 != 'R' && m1 != 'S' && m1 != 'P') || (m2 != 'R' && m2 != 'S' && m2 != 'P')) {
        res1 = res2 = "Ошибка, кто-то ввел неверную букву!";
    } else if (m1 == m2) {
        res1 = res2 = "Ничья, оба выбрали " + std::string(1, m1);
    } else if ((m1 == 'R' && m2 == 'S') ||
               (m1 == 'S' && m2 == 'P') ||
               (m1 == 'P' && m2 == 'R')) {
        res1 = "Победа! Ваш ход: " + std::string(1, m1) + ", соперник: " + std::string(1, m2);
        res2 = "Поражение! Ваш ход: " + std::string(1, m2) + ", соперник: " + std::string(1, m1);
    } else {
        res1 = "Поражение! Ваш ход: " + std::string(1, m1) + ", соперник: " + std::string(1, m2);
        res2 = "Победа! Ваш ход: " + std::string(1, m2) + ", соперник: " + std::string(1, m1);
    }

    player1.sendMsg(res1);
    player2.sendMsg(res2);

    return 0;
}
