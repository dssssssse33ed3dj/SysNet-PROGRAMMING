#pragma once

#ifndef SERIALIZED_DATA_HPP
#define SERIALIZED_DATA_HPP

#include <string>
#include <iostream>
#include <cstring>
#include <cstdint>
#include <network_common.hpp>

// В MinGW-w64 нет встроенных htonll / ntohll, добавляем их для 64-битных чисел
#if defined(__MINGW32__) || defined(__MINGW64__)
inline uint64_t htonll(uint64_t val)
{
    return (htonl(1) == 1) ? val : __builtin_bswap64(val);
}

inline uint64_t ntohll(uint64_t val)
{
    return (ntohl(1) == 1) ? val : __builtin_bswap64(val);
}
#endif

class Data
{
public:
    Data(std::string applicant, std::string description, int32_t priority, double hours)
        : applicant_(std::move(applicant))
        , description_(std::move(description))
        , priority_(priority)
        , hours_(hours)
    {}

    void SendTo(socket_t sock) const
    {
        SendString(sock, applicant_);
        SendString(sock, description_);

        // 32-битное целое число (приоритет) -> Big-Endian через htonl
        uint32_t netPriority = htonl(static_cast<uint32_t>(priority_));
        ssize_t bytes = send(sock, reinterpret_cast<const char*>(&netPriority), static_cast<netsize_t>(sizeof(netPriority)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }

        // 64-битное вещественное число (время в часах) -> uint64_t -> Big-Endian через htonll
        static_assert(sizeof(double) == sizeof(uint64_t));
        uint64_t rawHours = 0;
        std::memcpy(&rawHours, &hours_, sizeof(double));
        uint64_t netHours = htonll(rawHours);

        bytes = send(sock, reinterpret_cast<const char*>(&netHours), static_cast<netsize_t>(sizeof(netHours)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }
    }

    static Data ReceiveFrom(socket_t sock)
    {
        std::string applicant = ReceiveString(sock);
        std::string description = ReceiveString(sock);

        uint32_t netPriority = 0;
        ssize_t bytes = recv(sock, reinterpret_cast<char*>(&netPriority), static_cast<netsize_t>(sizeof(netPriority)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }
        int32_t priority = static_cast<int32_t>(ntohl(netPriority));

        uint64_t netHours = 0;
        bytes = recv(sock, reinterpret_cast<char*>(&netHours), static_cast<netsize_t>(sizeof(netHours)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }
        uint64_t rawHours = ntohll(netHours);
        double hours = 0.0;
        std::memcpy(&hours, &rawHours, sizeof(double));

        return Data(std::move(applicant), std::move(description), priority, hours);
    }

    friend std::ostream& operator<<(std::ostream& s, const Data& data)
    {
        return s << "=== Заявка в техподдержку ===\n"
                 << "Заявитель: " << data.applicant_ << "\n"
                 << "Описание проблемы: " << data.description_ << "\n"
                 << "Приоритет: " << data.priority_ << "\n"
                 << "Время решения (ч): " << data.hours_ << "\n"
                 << "=============================";
    }

private:
    static void SendString(socket_t sock, const std::string& str)
    {
        size_t size = str.size();
        static_assert(sizeof(size) == 8);

        size_t netsize = htonll(size);
        ssize_t bytes = send(sock, reinterpret_cast<const char*>(&netsize), static_cast<netsize_t>(sizeof(netsize)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }

        if (size > 0)
        {
            bytes = send(sock, str.c_str(), static_cast<netsize_t>(size), 0);
            if (bytes <= 0)
            {
                throw std::exception{};
            }
        }
    }

    static std::string ReceiveString(socket_t sock)
    {
        size_t netsize = 0;
        ssize_t bytes = recv(sock, reinterpret_cast<char*>(&netsize), static_cast<netsize_t>(sizeof(netsize)), 0);
        if (bytes <= 0)
        {
            throw std::exception{};
        }

        size_t size = ntohll(netsize);
        std::string str(size, '\0');
        if (size > 0)
        {
            bytes = recv(sock, str.data(), static_cast<netsize_t>(size), 0);
            if (bytes <= 0)
            {
                throw std::exception{};
            }
        }
        return str;
    }

    std::string applicant_;
    std::string description_;
    int32_t priority_;
    double hours_;
};

#endif // SERIALIZED_DATA_HPP
