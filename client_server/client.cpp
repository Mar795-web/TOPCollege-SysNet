#include "TcpClient.h"

#include <iostream>
#include <string>
#include <cstdint>
#include <exception>

int main()
{
    try
    {
        TcpClient client;

        std::cout << "Enter IP-address [xxx.xxx.xxx.xxx:ppppp]: "
            << std::endl;

        std::string line;
        std::getline(std::cin, line);

        std::size_t colon = line.find(':');

        if (colon == std::string::npos)
            throw std::runtime_error("Wrong IP address format");

        std::string address = line.substr(0, colon);
        int port = std::stoi(line.substr(colon + 1));

        if (port < 1 || port > 65535)
            throw std::runtime_error("Wrong port");

        client.Connect(address, static_cast<std::uint16_t>(port));

        std::cout << "Connected! Enter messages (.exit to quit):"
            << std::endl;

        while (std::getline(std::cin, line))
        {
            if (line == ".exit")
                break;

            client.SendData(line);

            std::string response = client.ReceiveData(4096);

            if (response.empty())
                break;

            std::cout << "Server: " << response << std::endl;
        }

        client.CloseSocket();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Client error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
