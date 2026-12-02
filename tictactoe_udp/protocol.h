#pragma once
#include <cstdint>

enum PktType : int32_t {
    REGISTER      = 0,  // client -> server: "хочу играть"
    REGISTER_OK   = 1,  // server -> client: "ты игрок N"
    REGISTER_FULL = 2,  // server -> client: "мест нет" / "ты не наш"
    MOVE          = 3,  // client -> server: ход
    MOVE_OK       = 4,  // server -> client: ход принят, доска
    MOVE_INVALID  = 5,  // server -> client: ход отклонён
    GAME_OVER     = 6,  // server -> client: игра кончилась
};

struct Packet {
    int32_t type;
    int32_t player;     // 1 или 2
    int32_t row, col;   // координаты хода 0..2
    int32_t board[9];   // -1 пусто, 1/2 — фишки (row*3+col)
    int32_t winner;     // 0 — ничья, 1/2 — победитель
};