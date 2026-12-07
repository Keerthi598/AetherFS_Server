#pragma once
#include "TcpConnection.hpp"
#include "Protocol.hpp"
#include "BufferPool.hpp"
#include "BufferFileLease.hpp"

class ClientSessionHandler {
public:
    ClientSessionHandler(BufferPool* BufferPool);
    ~ClientSessionHandler();

    void newConnection(TcpConnection &&tcpConn);
    void process();

private:
    TcpConnection tcpConn_;
    BufferPool* bufferPool_;
    // BufferF
    void processUploadRequest(InitialUploadMetaData& metaData);
};