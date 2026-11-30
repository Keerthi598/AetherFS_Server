#pragma once
#include "TcpListener.hpp"
#include "ThreadPool.hpp"

using RegSocket = TcpSocket;

class NetworkServer {
public:
    NetworkServer(uint16_t port);

    void start();
    
    void stop();

private:
    TcpListener listener_;
    ThreadPool worker_pool_;
    RegSocket stop_server_fd_;
};