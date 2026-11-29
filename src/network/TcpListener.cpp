#include "TcpListener.hpp"

TcpListener::TcpListener(uint16_t port) 
    : socket_(AF_INET, SOCK_STREAM){
    
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);

    // Error Handling Needed Here
    bind(
        socket_.get(), 
        (struct sockaddr*)&addr, 
        sizeof(addr)
    );

    listen(
        socket_.get(),
        5
    );

    // std::cout << "[TcpListener.cpp] [Port: " << port << " ] The listener is successfully created and is listening\n";
}

TcpConnection TcpListener::accept_req() {
    sockaddr_in client_addr{};
    socklen_t len = sizeof(client_addr);
    int client_fd = -1;
    client_fd = ::accept(
        socket_.get(), 
        reinterpret_cast<sockaddr*>(&client_addr), 
        &len);

    return std::move(TcpConnection(TcpSocket::adopt(client_fd), client_addr));
}

void TcpListener::close() {
    socket_.close();
}

TcpListener::~TcpListener() {
    socket_.close();
}