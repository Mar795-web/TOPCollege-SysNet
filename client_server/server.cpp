#include "TcpServer.h"

#include <iostream>
#include <string>

int main()
{
    try
    {
        TcpServer server;

        std::string address = "127.0.0.1";
        std::uint16_t port = 12345;

        server.Start(address, port, 1);

        std::cout << "Server started on "
            << address << ":" << port << std::endl;

        TcpClient client = server.Accept();

        std::cout << "Client connected!" << std::endl;

        while (true)
        {
            std::string data = client.ReceiveData(64);

            if (data.empty())
                break;

            std::cout << data << std::endl;

            client.SendData(data);
        }

        client.CloseSocket();
        server.CloseSocket();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
