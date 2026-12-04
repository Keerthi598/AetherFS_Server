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

void TcpConnection::readData(char* data_buffer, int length)
{
    // char buff[50];
    // for (int i = 0; i < 50; ++i)
    //     buff[i] = 0;
    // read(socket_.get(), buff, sizeof(buff));
    // std::cout << "  [Data Received] " << buff << "\n";

    int totalReceived = 0;
    while (totalReceived < length) {
        int received = read(
            socket_.get(),
            data_buffer + totalReceived,
            length - totalReceived
        );

        totalReceived += received;

        if (received == -1) {
            // ERROR HANDLING TO BE DONE
        }
    }
}

void TcpConnection::closeConnection() {
    socket_.close();
}
