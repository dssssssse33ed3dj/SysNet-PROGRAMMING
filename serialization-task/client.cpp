// Это реализация клиента. Для него необходимо:
// - создать файловый дескриптор сокета
// - подключиться по адресу и прикрепить подключение к сокету
// - читать/писать данные по сокету
#include <network_common.hpp>
#include "serialized_data.hpp"

#include <iostream>
#include <string>
#include <cstring>
#include <exception>

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    std::cout << std::unitbuf;

    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror(errno) << std::endl;
        return 1;
    }

    std::cout << "Enter IP-address to connect to [127.0.0.1:12345]:" << std::endl;

    std::string line;
    std::getline(std::cin, line);

    std::string address;
    short port;
    try
    {
        size_t colon = line.find(':');
        if (colon == std::string::npos)
        {
            throw std::exception{};
        }
        address = line.substr(0, colon);
        port = static_cast<short>(std::stoi(line.substr(colon + 1)));
    }
    catch (const std::exception&)
    {
        std::cerr << "Error occured: wrong IP address format" << std::endl;
        close(sock);
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    int rv = connect(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error connecting to server: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Connected to support server!" << std::endl;

    while (true)
    {
        std::cout << "\nВведите имя заявителя (или .exit для выхода): ";
        std::string applicant;
        if (!std::getline(std::cin, applicant) || applicant == ".exit")
        {
            break;
        }

        std::cout << "Введите описание проблемы: ";
        std::string description;
        if (!std::getline(std::cin, description))
        {
            break;
        }

        int32_t priority = 1;
        while (true)
        {
            std::cout << "Введите приоритет (целое число, например 1-3): ";
            std::string prioStr;
            if (!std::getline(std::cin, prioStr))
            {
                break;
            }
            try
            {
                priority = std::stoi(prioStr);
                break;
            }
            catch (const std::exception&)
            {
                std::cout << "Ошибка: введите целое число!" << std::endl;
            }
        }

        double hours = 0.0;
        while (true)
        {
            std::cout << "Введите время решения в часах (вещественное число, например 2.5): ";
            std::string hoursStr;
            if (!std::getline(std::cin, hoursStr))
            {
                break;
            }
            try
            {

                for (char& ch : hoursStr)
                {
                    if (ch == ',') ch = '.';
                }
                hours = std::stod(hoursStr);
                break;
            }
            catch (const std::exception&)
            {
                std::cout << "Ошибка: введите число!" << std::endl;
            }
        }

        Data data(applicant, description, priority, hours);
        try
        {
            data.SendTo(sock);
            std::cout << "Заявка успешно сериализована и отправлена на сервер!" << std::endl;
        }
        catch (const std::exception&)
        {
            std::cerr << "Could not send data!" << std::endl;
            break;
        }
    }

    close(sock);
    Cleanup();
    return 0;
}
