#include <network_common.hpp>
#include "tcpsocket.hpp"

#include <iostream>
#include <string>
#include <stdexcept>

class TcpClient : private TcpSocket
{
public:
    using TcpSocket::sendData;

    TcpClient(const std::string& ip, short port)
    {
        sockaddr_in server{};
        server.sin_family = AF_INET;
        server.sin_port = htons(port);

        if (inet_pton(AF_INET, ip.c_str(), &server.sin_addr) != 1)
            throw std::runtime_error("Invalid IP address");

        if (connect(sock_,
                    reinterpret_cast<sockaddr*>(&server),
                    sizeof(server)) < 0)
        {
            throw std::runtime_error(
                std::string("Connection failed: ") + std::strerror(errno));
        }
    }
};

int main()
{
    Startup();

    try
    {
        std::string input;

        std::cout << "Enter server address (IP:PORT): ";
        std::getline(std::cin, input);

        auto separator = input.find(':');

        if (separator == std::string::npos)
            throw std::runtime_error("Incorrect address format");

        std::string ip = input.substr(0, separator);
        short port = static_cast<short>(
            std::stoi(input.substr(separator + 1)));

        TcpClient tcp(ip, port);

        std::cout << "Connection established. Enter messages:"
                  << std::endl;

        while (std::getline(std::cin, input))
        {
            if (input == ".exit")
                break;

            tcp.sendData(input);
        }
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        Cleanup();
        return 1;
    }

    Cleanup();
    return 0;
}
