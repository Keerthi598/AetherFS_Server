#pragma once
// Port 45000
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>

class TcpSocket {
public:
    TcpSocket(int domain, int type, int protocol = 0) {
        // fd_ = -1;
        fd_ = ::socket(domain, type, protocol);

        if (fd_ == -1) {
            // Error Handling To Be Done
            std::cout << "[TcpSocket.hpp]   TcpSocket could not create a socket\n";
        }
    }

    void close() {
        if (fd_ > 0) {
            ::close(fd_);
            fd_ = -1;
        }
    }

    ~TcpSocket() {
        close();
    }

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept {
        fd_ = std::exchange(other.fd_, -1);
    }

    TcpSocket& operator=(TcpSocket&& other) noexcept {
        if (this != &other) {
            if (fd_ > 0) {
                ::close(fd_);
            }

            fd_ = std::exchange(other.fd_, -1);
        }

        return *this;
    }

    [[nodiscard]] int get() const noexcept {
        return fd_;
    }

    [[nodiscard]] explicit operator bool() const noexcept {
        return fd_ != -1;
    }

    static TcpSocket adopt(int fd) {
        // if (fd == -1) {
        //     // Error Handling To Be Done
        //     std::cout << "[TcpSocket.hpp]   Giving an invalid file descriptor to adopt\n";
        // }

        // if (fd == 0) {
        //     // Error Handling To Be Done
        //     std::cout << "[TcpSocket.hpp]   Got a zero problem \n";
        // }

        return TcpSocket(fd, AdoptTag{});
    }

private:
    int fd_ = -1;

    struct AdoptTag {};
    TcpSocket(int fd, AdoptTag) : fd_(fd) {}
};