// Это реализация сервера HTTP. Для него необходимо:
// - реализация сервера на основе протокола TCP
// - основной порт HTTP: 80, дополнительный (8080)
// - протокол HTTP - текстовый
//
// Формат:
// Имеется три секции: REQ/RES LINE, HEADERS, BODY
// 1) В первой строке (первой секции) указываются через пробел следующие данные.
//    Для запроса (REQ - Request):
//    - Запрос HTTP (GET/POST/PATCH/PUT/DELETE/...)
//    - Маршрут, URI - Unified Resource Identifier (текстовая строка в формате пути, начинающаяся со /)
//    - Версия HTTP (HTTP/2, HTTP/3, HTTP/1)
//    Для ответа (RES - Response):
//    - Версия HTTP (дублируется из REQ)
//    - Статус HTTP (ответ в числовом виде):
//      1) 100 - информационные сообщения
//      2) 200 - успешные ответы
//      3) 300 - перенаправления
//      4) 400 - ошибки клиента 
//      5) 500 - ошибки сервера
//    - (дополнительно) текстовая расшифровка статуса
// 2) N строк в формате Name: Value - заголовки
//    - Обязательно: Host: <...>
//    - Другие: Content-Type: <...>
//    - !!! После заголовков идет пустая строка ВСЕГДА.
// 3) (необязательно) Тело - произвольный текст 

#define WIN32_LEAN_AND_MEAN

#include "response.hpp"
#include <windows.h>
#include <network_common.hpp>
#include <polling.hpp>

#include <iostream>
#include <fstream>
#include <filesystem>
#include <cstring>
#include <csignal>
#include <string>
#include <sstream>

namespace fs = std::filesystem;

#if defined(_WIN32) || defined(WIN32)
using sockopt_t = char;
#else
using sockopt_t = int;
#endif

volatile bool run = true;
constexpr int maxRecvTimeout = 1000;

int main(int argc, char* argv[])
{

// отключение буферизации вввода, чтобы сообщения сразу появлялись в консоли
      std::cout << std::unitbuf;
    std::cerr << std::unitbuf;

    auto stopHandler = [](int){ run = false; };
    std::signal(SIGINT, stopHandler);
    std::signal(SIGTERM, stopHandler);

    // получаем путь к директории, где лежит server.exe
    char exePathBuf[MAX_PATH];
    GetModuleFileNameA(nullptr, exePathBuf, MAX_PATH);
    fs::path exeDir = fs::path(exePathBuf).parent_path();

    Startup();

    socket_t sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == INVALID_SOCKET)
    {
        std::cerr << "Error creating socket: " << std::strerror(errno) << std::endl;
        return 1;
    }

    std::string address = "127.0.0.1";
    short port = 8080;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, address.c_str(), &addr.sin_addr);

    const sockopt_t opt = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    int rv = bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof(sockaddr_in));
    if (rv == -1)
    {
        std::cerr << "Error binding socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    rv = listen(sock, 1);
    if (rv == -1)
    {
        std::cerr << "Error listening socket: " << std::strerror(errno) << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Started listening connections on " << address << ":" << port << std::endl;
    std::cout << "Serving files from: " << exeDir.string() << std::endl;

    pollfd psock{ sock, POLLIN, 0 };
    while (run)
    {
        if (poll(&psock, 1, -1) == -1)
        {
            run = false;
            break;
        }

        socket_t client = accept(sock, nullptr, nullptr);
        if (client == INVALID_SOCKET)
        {
            std::cerr << "Error accepting client: " << std::strerror(errno) << std::endl;
            close(sock);
            return 1;
        }

        std::string allData;
        allData.reserve(256);
        char buffer[256];

        pollfd ps{ client, POLLIN, 0 };
        while (poll(&ps, 1, maxRecvTimeout) > 0)
        {
            ssize_t bytes = recv(client, buffer, static_cast<netsize_t>(sizeof(buffer)), 0);
            if (bytes <= 0)
            {
                break;
            }
            allData.append(buffer, bytes);
        }

        std::istringstream ss(allData);
        std::string requestLine;
        std::getline(ss, requestLine);

        std::istringstream req(requestLine);
        std::string request;
        std::string uri;
        std::string version;
        req >> request >> uri >> version;

        if (version.empty())
        {
            version = "HTTP/1.1";
        }

        std::cout << "Requested: " << request << ", route: " << uri << ", version: " << version << std::endl;

        std::string data;
        if (request != "GET")
        {
            std::cerr << "Incorrect request!" << std::endl;
            Response res(version, HttpCode::METHOD_NOT_ALLOWED);
            data = res.Serialize();
        }
        else
        {
     
            std::string relPathStr = (!uri.empty() && uri[0] == '/') ? uri.substr(1) : uri;

            fs::path targetPath = fs::weakly_canonical(exeDir / relPathStr);
            std::string ext = targetPath.extension().string();
   
            std::string targetStr = targetPath.string();
            std::string exeDirStr = exeDir.string();
            bool isInsideExeDir = (targetStr.rfind(exeDirStr, 0) == 0);
            bool isAllowedExt = (ext == ".txt" || ext == ".log");

            if (!relPathStr.empty() && isInsideExeDir && isAllowedExt && fs::is_regular_file(targetPath))
            {
                std::ifstream file(targetPath, std::ios::binary);
                if (file.is_open())
                {
                    std::ostringstream fileContent;
                    fileContent << file.rdbuf();

                    Response res(version, HttpCode::OK);
                    res.AddData(MimeType::TEXT_PLAIN, fileContent.str());
                    data = res.Serialize();
                }
                else
                {
                    Response res(version, HttpCode::NOT_FOUND);
                    res.AddData(MimeType::TEXT_PLAIN, "404 Not Found");
                    data = res.Serialize();
                }
            }
            else
            {
                Response res(version, HttpCode::NOT_FOUND);
                res.AddData(MimeType::TEXT_PLAIN, "404 Not Found");
                data = res.Serialize();
            }
        }

        send(client, data.c_str(), static_cast<netsize_t>(data.size()), 0);
        close(client);
    }

    close(sock);
    Cleanup();
    return 0;
}