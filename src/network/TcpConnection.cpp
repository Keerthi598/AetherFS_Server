#include "TcpConnection.hpp"
#include <iostream>

TcpConnection::TcpConnection(TcpConnection &&other) noexcept 
    : socket_(std::move(other.socket_)),
    peer_(std::move(other.peer_)){

}

TcpConnection& TcpConnection::operator=(TcpConnection &&other) noexcept {
    socket_ = std::move(other.socket_);
    peer_ = std::move(other.peer_);

    return *this;
}

TcpConnection::~TcpConnection() {
    closeConnection();
}

void TcpConnection::readData()
{
    char buff[50];
    for (int i = 0; i < 50; ++i)
        buff[i] = 0;

    read(socket_.get(), buff, sizeof(buff));

    std::cout << "  [Data Received] " << buff << "\n";
}

void TcpConnection::closeConnection() {
    socket_.close();
}
