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

int TcpConnection::readData(char* data_buffer, int length)
{
    int total_received = 0;
    while (total_received < length) {
        int received = read(
            socket_.get(),
            data_buffer + total_received,
            length - total_received
        );


        if (received == -1) {
            // ERROR HANDLING TO BE DONE
            int err = errno; // Save errno immediately before calling other functions
            std::cerr << "TCP Read failed (errno " << err << "): " 
                  << std::strerror(err) << " Total received so far: " << total_received << '\n';
            std::cout << "Socket: " << socket_.get() << "\n";
            std::cout << "Buffer: " << static_cast<void*>(data_buffer) << "\n";
            std::cout << "Length: " << length << "\n";
            return -1;
        }

        if (received == 0) {
            // ERROR HANDLING TO BE DONE
            std::cout << "Closed Prematurely\n";
            int err = errno; // Save errno immediately before calling other functions
            std::cerr << "TCP Read failed (errno " << err << "): " 
                  << std::strerror(err) << " Total received so far: " << total_received << '\n';
            return -1;
        }

        total_received += received;
    }

    return 0;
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


        if (sent == -1) {
            // ERROR HANDLING TO BE DONE
            int err = errno; // Save errno immediately before calling other functions
            std::cerr << "TCP Send failed (errno " << err << "): " 
                  << std::strerror(err) << " Total sent so far: " << total_sent << '\n';

            return -1;
        }

        total_sent += sent;
    }

    return 0;
}

void TcpConnection::closeConnection() {
    socket_.close();
}
