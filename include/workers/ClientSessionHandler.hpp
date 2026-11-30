#pragma once
#include "TcpConnection.hpp"

class ClientSessionHandler {
public:
    ClientSessionHandler();
    ~ClientSessionHandler();

    void newConnection(TcpConnection &&tcpConn);
    void process();

private:
    TcpConnection tcpConn_;
};