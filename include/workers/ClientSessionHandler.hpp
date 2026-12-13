#pragma once
#include "TcpConnection.hpp"
#include "Protocol.hpp"
#include "BufferPool.hpp"
#include "DiscPool.hpp"
#include "BufferFileLease.hpp"

class ClientSessionHandler {
public:
    ClientSessionHandler(BufferPool* BufferPool, DiscPool* discPool);
    ~ClientSessionHandler();

    void newConnection(TcpConnection &&tcpConn);
    void process();

private:
    TcpConnection tcpConn_;
    BufferPool* bufferPool_;
    DiscPool* discPool_;
    // BufferF
    void processUploadRequest(InitialUploadMetaData& metaData);
};