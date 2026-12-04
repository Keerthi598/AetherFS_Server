#pragma once
#include "TcpConnection.hpp"
#include "Protocol.hpp"

class ClientSessionHandler {
public:
    ClientSessionHandler();
    ~ClientSessionHandler();

    void newConnection(TcpConnection &&tcpConn);
    void process();

private:
    TcpConnection tcpConn_;

    void processUploadRequest();
};