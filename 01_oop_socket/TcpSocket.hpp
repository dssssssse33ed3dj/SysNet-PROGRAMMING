#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

class TcpSocket {
protected:
    SOCKET sock_fd;

    static void initWinsock() {
        static bool initialized = false;
        if (!initialized) {
            WSADATA wsaData;
            WSAStartup(MAKEWORD(2, 2), &wsaData);
            initialized = true;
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

    bool connectTo(const std::string& ip, int port) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        inet_pton(AF_INET, ip.c_str(), &addr.sin_addr);

        return connect(sock_fd, (sockaddr*)&addr, sizeof(addr)) != SOCKET_ERROR;
    }

public:
    TcpSocket() {
        initWinsock();
        sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    }

    explicit TcpSocket(SOCKET fd) : sock_fd(fd) {}

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept : sock_fd(other.sock_fd) {
        other.sock_fd = INVALID_SOCKET;
    }

    virtual ~TcpSocket() {
        if (sock_fd != INVALID_SOCKET) {
            closesocket(sock_fd);
        }
    }

    void sendData(const std::string& msg) {
        send(sock_fd, msg.c_str(), (int)msg.size(), 0);
    }

    std::string receiveString() {
        char buffer[1024] = {0};
        int bytes = recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
        if (bytes <= 0) return "";
        return std::string(buffer, bytes);
    }

    void sendData(const std::vector<char>& data) {
        send(sock_fd, data.data(), (int)data.size(), 0);
    }

    std::vector<char> receiveBytes() {
        char buffer[1024] = {0};
        int bytes = recv(sock_fd, buffer, sizeof(buffer), 0);
        if (bytes <= 0) return {};
        return std::vector<char>(buffer, buffer + bytes);
    }
};

class TcpClient : private TcpSocket {
public:

    using TcpSocket::connectTo;
    using TcpSocket::sendData;
    using TcpSocket::receiveString;
    using TcpSocket::receiveBytes;
};

class TcpServer : private TcpSocket {
public:
    using TcpSocket::bindAndListen;

    
    TcpSocket acceptClient() {
        SOCKET client_fd = accept(sock_fd, nullptr, nullptr);
        return TcpSocket(client_fd);
    }
};