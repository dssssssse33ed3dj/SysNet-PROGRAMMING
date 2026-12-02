#include <iostream>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "protocol.h"

#define SERVER_IP "127.0.0.1"
#define PORT 8888

void printBoard(char b[3][3]) {
    std::cout << "\n  0   1   2\n";
    for (int i = 0; i < 3; ++i) {
        std::cout << i << " ";
        for (int j = 0; j < 3; ++j) {
            std::cout << b[i][j];
            if (j < 2) std::cout << " | ";
        }
        std::cout << "\n";
        if (i < 2) std::cout << " ---+---+---\n";
    }
    std::cout << "\n";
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
    servAddr.sin_port = htons(PORT);
    inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr);

    ClientPacket joinPkt{MSG_JOIN, 0, 0, 0};
    sendto(sock, reinterpret_cast<const char*>(&joinPkt), sizeof(joinPkt), 0, reinterpret_cast<const sockaddr*>(&servAddr), sizeof(servAddr));

    int myId = 0;

    while (true) {
        ServerPacket inPkt{};
        int len = sizeof(servAddr);
        int n = recvfrom(sock, reinterpret_cast<char*>(&inPkt), sizeof(inPkt), 0, reinterpret_cast<sockaddr*>(&servAddr), &len);
        if (n != sizeof(ServerPacket)) continue;

        if (inPkt.status == STATUS_FULL) {
            std::cout << "[Server]: " << inPkt.message << "\n";
            break;
        }

        myId = inPkt.player_id;
        printBoard(inPkt.board);
        std::cout << "[Server]: " << inPkt.message << "\n";

        if (inPkt.status == STATUS_WIN || inPkt.status == STATUS_DRAW) {
            break;
        }

        if (inPkt.status == STATUS_YOUR_TURN || inPkt.status == STATUS_INVALID_MOVE) {
            int r, c;
            std::cout << "Enter row and col (e.g. 1 2): ";
            if (!(std::cin >> r >> c)) {
                std::cin.clear();
                std::cin.ignore(10000, '\n');
                r = -1; c = -1;
            }
            ClientPacket movePkt{MSG_MOVE, myId, r, c};
            sendto(sock, reinterpret_cast<const char*>(&movePkt), sizeof(movePkt), 0, reinterpret_cast<const sockaddr*>(&servAddr), sizeof(servAddr));
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
