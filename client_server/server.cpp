#include <network_common.hpp>
#include "tcpsocket.hpp"

#include <iostream>
#include <string>
#include <stdexcept>

class TcpServer : private TcpSocket
{
public:
    using TcpSocket::sendData;

    TcpServer(const std::string& ip, short port)
    {
        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(port);

        if (inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr) != 1)
            throw std::runtime_error("Invalid server IP address");

        if (bind(sock_, reinterpret_cast<sockaddr*>(&serverAddr),
                 sizeof(serverAddr)) == -1)
        {
            throw std::runtime_error(
                std::string("Bind failed: ") + std::strerror(errno));
        }

        if (listen(sock_, 1) == -1)
        {
            throw std::runtime_error(
                std::string("Listen failed: ") + std::strerror(errno));
        }
    }

    TcpSocket acceptClient()
    {
        socket_t newSocket = accept(sock_, nullptr, nullptr);

        if (newSocket == INVALID_SOCKET)
        {
            throw std::runtime_error(
                std::string("Client connection failed: ") +
                std::strerror(errno));
        }

        return TcpSocket(newSocket);
    }
};

int main()
{
    Startup();

    try
    {
        const std::string ip = "127.0.0.1";
        const short port = 12345;

        TcpServer tcpServer(ip, port);

        std::cout << "Server is running at "
                  << ip << ":" << port << std::endl;

        TcpSocket connection = tcpServer.acceptClient();

        std::string message;

        while (connection.receive(message))
        {
            std::cout << "Received: " << message << std::endl;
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
