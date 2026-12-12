#include "TcpConnection.hpp"
#include <iostream>
#include <cstring>      // std::strerror
#include <cerrno>       // errno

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

    int total_received = 0;
    while (total_received < length) {
        int received = read(
            socket_.get(),
            data_buffer + total_received,
            length - total_received
        );

        total_received += received;
        std::cout << "Total Received: " << total_received << "\n";

        if (received == -1) {
            // ERROR HANDLING TO BE DONE
            std::cout << "We got an error fam\n";
            int err = errno; // Save errno immediately before calling other functions
            std::cerr << "TCP send failed (errno " << err << "): " 
                  << std::strerror(err) << '\n';
            return;
        }
    }
}

int TcpConnection::sendData(char *data_buffer, int length) {
    int total_sent = 0;
    while (total_sent < length) {
        int sent = send(
            socket_.get(),
            data_buffer + total_sent,
            length - total_sent,
            0
        );

        total_sent += sent;

        if (sent == -1) {
            // ERROR HANDLING TO BE DONE
            return -1;
        }
    }

    return 0;
}

void TcpConnection::closeConnection() {
    socket_.close();
}
