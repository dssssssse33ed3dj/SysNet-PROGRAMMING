#pragma once
#include <cstdint>

// Типы сообщений от клиента к серверу
enum ClientMsgType : uint8_t {
    MSG_JOIN = 1,   // Запрос на подключение
    MSG_MOVE = 2    // Ход игрока
};

// Статусы ответа от сервера клиенту
enum ServerStatus : uint8_t {
    STATUS_WAIT_OPPONENT = 1, // Ожидание второго игрока
    STATUS_YOUR_TURN     = 2, // Твой ход
    STATUS_WAIT_TURN     = 3, // Ход противника
    STATUS_INVALID_MOVE  = 4, // Невозможный ход
    STATUS_WIN           = 5, // Победа (смотри поле winner)
    STATUS_DRAW          = 6, // Ничья
    STATUS_FULL          = 7  // Сервер занят (третий лишний)
};

// Пакет от клиента
struct ClientPacket {
    uint8_t type;      // ClientMsgType
    int32_t player_id; // 1 или 2 (0 при первом подключении)
    int32_t row;       // Строка (0..2)
    int32_t col;       // Столбец (0..2)
};

// Пакет от сервера
struct ServerPacket {
    uint8_t status;      // ServerStatus
    int32_t player_id;   // Назначенный номер игрока (1 -> 'X', 2 -> 'O')
    char board[3][3];    // Текущее игровое поле
    char winner;         // 'X', 'O' или ' '
    char message[128];   // Текстовое пояснение для вывода
};
