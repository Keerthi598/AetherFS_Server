#pragma once
// Port 45000
#include "TcpSocket.hpp"
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

class TcpConnection {
public:
    TcpConnection(TcpSocket socket, sockaddr_in peer_addr) noexcept
        : socket_(std::move(socket)), peer_(peer_addr) { }

    TcpConnection(TcpConnection&& other) noexcept;
    TcpConnection& operator=(TcpConnection&& other) noexcept;

    TcpConnection() = delete;
    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    ~TcpConnection();

    int readData(char* data_buffer, int length);
    int sendData(char* data_buffer, int length);
    void closeConnection();

    int getSocket() { return socket_.get(); };

private:
    TcpSocket socket_;
    sockaddr_in peer_;
};