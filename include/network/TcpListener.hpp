#pragma once
// Port 45000
#include "TcpSocket.hpp"
#include "TcpConnection.hpp"
#include <iostream>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

class TcpListener {
public:
    explicit TcpListener(uint16_t port);
    TcpListener() = delete;

    TcpConnection accept_req();
    int get_underlying_fd() { return socket_.get(); }

    void close();

    ~TcpListener();

private:
    TcpSocket socket_;
    int zeros_{0};
    int z[20] {-1};
};