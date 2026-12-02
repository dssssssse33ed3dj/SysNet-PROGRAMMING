#pragma once
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

class Socket {
private:
    SOCKET sock_fd;

    static void initWinsock() {
        static bool initialized = false;
        if (!initialized) {
            WSADATA wsaData;
            WSAStartup(MAKEWORD(2, 2), &wsaData);
            initialized = true;
        }
    }

public:
    Socket() {
        initWinsock();
        sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    }

    Socket(SOCKET fd) : sock_fd(fd) {}

    ~Socket() {
        if (sock_fd != INVALID_SOCKET) {
            closesocket(sock_fd);
        }
    }

    bool bindAndListen(int port) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (bind(sock_fd, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) return false;
        if (listen(sock_fd, 5) == SOCKET_ERROR) return false;
        return true;
    }

    SOCKET acceptClient() {
        return accept(sock_fd, nullptr, nullptr);
    }

    bool connectTo(const std::string& ip, int port) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

        return connect(sock_fd, (sockaddr*)&addr, sizeof(addr)) != SOCKET_ERROR;
    }

    void sendMsg(const std::string& msg) {
        send(sock_fd, msg.c_str(), (int)msg.size(), 0);
    }

    std::string receiveMsg() {
        char buffer[1024] = {0};
        int bytes = recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) return "";
        return std::string(buffer, bytes);
    }
};
