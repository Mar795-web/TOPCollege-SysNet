#include "TcpSocket.h"

#include <stdexcept>
#include <algorithm>
#include <limits>
#include <utility>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cerrno>
#endif

namespace
{
#ifdef _WIN32
    class WinsockRuntime
    {
    public:
        WinsockRuntime()
        {
            WSADATA data{};
            if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
                throw std::runtime_error("WSAStartup failed");
        }

        ~WinsockRuntime()
        {
            WSACleanup();
        }
    };

    void EnsureNetwork()
    {
        static WinsockRuntime runtime;
        (void)runtime;
    }

    void CloseHandle(std::intptr_t handle)
    {
        closesocket(static_cast<SOCKET>(handle));
    }

    int LastError()
    {
        return WSAGetLastError();
    }
#else
    void EnsureNetwork() {}

    void CloseHandle(std::intptr_t handle)
    {
        close(static_cast<int>(handle));
    }

    int LastError()
    {
        return errno;
    }
#endif
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : socketHandle(std::exchange(other.socketHandle, -1))
{
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
{
    if (this != &other)
    {
        CloseSocket();
        socketHandle = std::exchange(other.socketHandle, -1);
    }
    return *this;
}

TcpSocket::~TcpSocket()
{
    CloseSocket();
}

void TcpSocket::CreateSocket()
{
    EnsureNetwork();

#ifdef _WIN32
    SOCKET result = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (result == INVALID_SOCKET)
        throw std::runtime_error("Socket creation failed");

    socketHandle = static_cast<std::intptr_t>(result);
#else
    int result = socket(AF_INET, SOCK_STREAM, 0);
    if (result < 0)
        throw std::runtime_error("Socket creation failed");

    socketHandle = result;
#endif
}

void TcpSocket::ConnectSocket(
    const std::string& address, uint16_t port)
{
    if (!IsValid())
        CreateSocket();

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);

    if (inet_pton(AF_INET, address.c_str(),
        &serverAddress.sin_addr) != 1)
        throw std::runtime_error("Invalid IP address");

#ifdef _WIN32
    int result = connect(
        static_cast<SOCKET>(socketHandle),
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress));
#else
    int result = connect(
        static_cast<int>(socketHandle),
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress));
#endif

    if (result != 0)
        throw std::runtime_error("Connection failed: "
            + std::to_string(LastError()));
}

void TcpSocket::BindSocket(
    const std::string& address, uint16_t port)
{
    if (!IsValid())
        CreateSocket();

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);

    if (inet_pton(AF_INET, address.c_str(),
        &serverAddress.sin_addr) != 1)
        throw std::runtime_error("Invalid IP address");

#ifdef _WIN32
    int result = bind(
        static_cast<SOCKET>(socketHandle),
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress));
#else
    int result = bind(
        static_cast<int>(socketHandle),
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress));
#endif

    if (result != 0)
        throw std::runtime_error("Bind failed: "
            + std::to_string(LastError()));
}

void TcpSocket::ListenSocket(int backlog)
{
#ifdef _WIN32
    int result = listen(
        static_cast<SOCKET>(socketHandle), backlog);
#else
    int result = listen(
        static_cast<int>(socketHandle), backlog);
#endif

    if (result != 0)
        throw std::runtime_error("Listen failed");
}

TcpSocket::TcpSocket(std::intptr_t handle)
    : socketHandle(handle)
{
}

void TcpSocket::AcceptSocket()
{
#ifdef _WIN32

    SOCKET client = accept(

        static_cast<SOCKET>(socketHandle),

        nullptr, nullptr);

    if (client == INVALID_SOCKET)

        throw std::runtime_error("Accept failed");

    return static_cast<std::intptr_t>(client);

#else

    int client = accept(

        static_cast<int>(socketHandle),

        nullptr, nullptr);

    if (client < 0)

        throw std::runtime_error("Accept failed");

    return client;

#endif
}

void TcpSocket::SendData(const std::string& data)
{
    if (!IsValid())
        throw std::runtime_error("Socket is not connected");

    std::size_t sent = 0;

    while (sent < data.size())
    {
        std::size_t remaining = data.size() - sent;
#ifdef _WIN32
        int count = static_cast<int>(
            std::min(remaining,
                static_cast<std::size_t>(
                    std::numeric_limits<int>::max())));

        int result = send(
            static_cast<SOCKET>(socketHandle),
            data.data() + sent, count, 0);
#else
        auto result = send(
            static_cast<int>(socketHandle),
            data.data() + sent, remaining, 0);
#endif

        if (result <= 0)
            throw std::runtime_error("Send failed");

        sent += static_cast<std::size_t>(result);
    }
}

void TcpSocket::SendData(const std::vector<char>& data)
{
    SendData(std::string(data.begin(), data.end()));
}

std::string TcpSocket::ReceiveData(std::size_t maxSize)
{
    if (!IsValid())
        throw std::runtime_error("Socket is not connected");

    if (maxSize == 0)
        return {};

    std::string data(maxSize, '\0');

#ifdef _WIN32
    int count = static_cast<int>(
        std::min(maxSize,
            static_cast<std::size_t>(
                std::numeric_limits<int>::max())));

    int received = recv(
        static_cast<SOCKET>(socketHandle),
        data.data(), count, 0);
#else
    auto received = recv(
        static_cast<int>(socketHandle),
        data.data(), maxSize, 0);
#endif

    if (received < 0)
        throw std::runtime_error("Receive failed");

    data.resize(static_cast<std::size_t>(received));
    return data;
}

std::vector<char> TcpSocket::ReceiveBytes(std::size_t maxSize)
{
    std::string data = ReceiveData(maxSize);
    return std::vector<char>(data.begin(), data.end());
}

void TcpSocket::CloseSocket() noexcept
{
    if (IsValid())
    {
        CloseHandle(socketHandle);
        socketHandle = -1;
    }
}

bool TcpSocket::IsValid() const noexcept
{
    return socketHandle != -1;
} 