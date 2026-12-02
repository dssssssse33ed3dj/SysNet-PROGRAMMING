#include <iostream>
#include <cstring>
#include <cstdio>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "protocol.h"

#define PORT 8888

bool isSameAddr(const sockaddr_in& a, const sockaddr_in& b) {
    return a.sin_addr.s_addr == b.sin_addr.s_addr && a.sin_port == b.sin_port;
}

char checkWinner(char b[3][3]) {
    for (int i = 0; i < 3; ++i) {
        if (b[i][0] != ' ' && b[i][0] == b[i][1] && b[i][1] == b[i][2]) return b[i][0];
        if (b[0][i] != ' ' && b[0][i] == b[1][i] && b[1][i] == b[2][i]) return b[0][i];
    }
    if (b[0][0] != ' ' && b[0][0] == b[1][1] && b[1][1] == b[2][2]) return b[0][0];
    if (b[0][2] != ' ' && b[0][2] == b[1][1] && b[1][1] == b[2][0]) return b[0][2];
    return ' ';
}

bool isBoardFull(char b[3][3]) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (b[i][j] == ' ') return false;
    return true;
}

void sendState(SOCKET sock, const sockaddr_in& addr, uint8_t status, int pid, char board[3][3], char winner, const char* msg) {
    ServerPacket pkt{};
    pkt.status = status;
    pkt.player_id = pid;
    std::memcpy(pkt.board, board, 9);
    pkt.winner = winner;
    std::strncpy(pkt.message, msg, sizeof(pkt.message) - 1);
    sendto(sock, reinterpret_cast<const char*>(&pkt), sizeof(pkt), 0, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) {
        std::cerr << "socket failed: " << WSAGetLastError() << "\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in servAddr{};
    servAddr.sin_family = AF_INET;
    servAddr.sin_addr.s_addr = INADDR_ANY;
    servAddr.sin_port = htons(PORT);

    if (bind(sock, reinterpret_cast<const sockaddr*>(&servAddr), sizeof(servAddr)) == SOCKET_ERROR) {
        std::cerr << "bind failed: " << WSAGetLastError() << "\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    std::cout << "UDP Server Tic-Tac-Toe started on port " << PORT << "...\n";

    sockaddr_in players[2]{};
    bool hasPlayer[2] = {false, false};
    char board[3][3];
    std::memset(board, ' ', sizeof(board));
    int currentTurn = 1;
    bool gameOver = false;

    while (!gameOver) {
        ClientPacket inPkt{};
        sockaddr_in clientAddr{};
        int len = sizeof(clientAddr);

        int n = recvfrom(sock, reinterpret_cast<char*>(&inPkt), sizeof(inPkt), 0, reinterpret_cast<sockaddr*>(&clientAddr), &len);
        if (n != sizeof(ClientPacket)) continue;

        int senderId = 0;
        if (hasPlayer[0] && isSameAddr(clientAddr, players[0])) senderId = 1;
        else if (hasPlayer[1] && isSameAddr(clientAddr, players[1])) senderId = 2;

        if (senderId == 0) {
            if (!hasPlayer[0]) {
                players[0] = clientAddr;
                hasPlayer[0] = true;
                std::cout << "Player 1 (X) connected.\n";
                sendState(sock, players[0], STATUS_WAIT_OPPONENT, 1, board, ' ', "You are Player 1 (X). Waiting for Player 2...");
            } else if (!hasPlayer[1]) {
                players[1] = clientAddr;
                hasPlayer[1] = true;
                std::cout << "Player 2 (O) connected. Game starts!\n";
                sendState(sock, players[0], STATUS_YOUR_TURN, 1, board, ' ', "Player 2 joined! Your turn (X).");
                sendState(sock, players[1], STATUS_WAIT_TURN, 2, board, ' ', "You are Player 2 (O). Wait for Player 1...");
            } else {
                std::cout << "Unknown client rejected.\n";
                sendState(sock, clientAddr, STATUS_FULL, 0, board, ' ', "Server is full: 2 players already in game.");
            }
            continue;
        }

        if (!hasPlayer[0] || !hasPlayer[1]) {
            sendState(sock, clientAddr, STATUS_WAIT_OPPONENT, senderId, board, ' ', "Waiting for second player...");
            continue;
        }

        if (inPkt.type == MSG_MOVE) {
            if (senderId != currentTurn) {
                sendState(sock, clientAddr, STATUS_INVALID_MOVE, senderId, board, ' ', "Not your turn!");
                continue;
            }

            int r = inPkt.row;
            int c = inPkt.col;
            if (r < 0 || r > 2 || c < 0 || c > 2 || board[r][c] != ' ') {
                sendState(sock, clientAddr, STATUS_INVALID_MOVE, senderId, board, ' ', "Invalid move! Cell is occupied or out of bounds.");
                continue;
            }

            board[r][c] = (senderId == 1) ? 'X' : 'O';
            char winner = checkWinner(board);

            if (winner != ' ') {
                char msg[128];
                std::snprintf(msg, sizeof(msg), "Game over! Winner: %c!", winner);
                sendState(sock, players[0], STATUS_WIN, 1, board, winner, msg);
                sendState(sock, players[1], STATUS_WIN, 2, board, winner, msg);
                std::cout << msg << "\n";
                gameOver = true;
            } else if (isBoardFull(board)) {
                sendState(sock, players[0], STATUS_DRAW, 1, board, ' ', "Game over! Draw!");
                sendState(sock, players[1], STATUS_DRAW, 2, board, ' ', "Game over! Draw!");
                std::cout << "Game over! Draw!\n";
                gameOver = true;
            } else {
                currentTurn = (currentTurn == 1) ? 2 : 1;
                int nextIdx = currentTurn - 1;
                int waitIdx = 1 - nextIdx;
                sendState(sock, players[nextIdx], STATUS_YOUR_TURN, currentTurn, board, ' ', "Your turn!");
                sendState(sock, players[waitIdx], STATUS_WAIT_TURN, 3 - currentTurn, board, ' ', "Opponent's turn. Please wait...");
            }
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
