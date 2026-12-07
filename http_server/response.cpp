#include "response.hpp"
#include <string>
#include <sstream>
#include <unordered_map>

namespace
{

#define ENUM_TO_STRING_CASE(x) case x: return #x 

std::string HttpCodeToString(HttpCode code)
{
    switch (code)
    {
    case HttpCode::OK:
        return "OK";
    case HttpCode::NOT_FOUND:
        return "NOT_FOUND";
    case HttpCode::METHOD_NOT_ALLOWED:
        return "METHOD_NOT_ALLOWED";
    default:
        throw std::exception{};
    }
}

#undef ENUM_TO_STRING_CASE

std::string MimeTypeToString(MimeType type)
{
    static const std::unordered_map<MimeType, std::string> conv{
        { MimeType::TEXT_PLAIN, "text/plain; charset=utf-8" },
        { MimeType::HTML, "text/html; charset=utf-8" },
    };

    return conv.at(type);
}

} // namespace


Response::Response(const std::string& version, HttpCode code)
    : version(version)
    , code(code)
{
    headers.emplace("Host", "127.0.0.1:8080");
}

void Response::AddHeader(std::string name, std::string value)
{
    headers.emplace(std::move(name), std::move(value));
}

void Response::AddData(MimeType mimeType, std::string data)
{
    headers.emplace("Content-Type", MimeTypeToString(mimeType));
    this->data.swap(data);
}

std::string Response::Serialize() const
{
    std::ostringstream allData;
    allData << version << " " << static_cast<int>(code) << " " << HttpCodeToString(code) << "\n";
    for (const auto& [name, value] : headers)
    {
        allData << name << ": " << value << "\n";
    }
    allData << "\n" << data;
    return allData.str();
}