#pragma once
#include "TcpConnection.hpp"
#include "Protocol.hpp"
#include "BufferPool.hpp"
#include "DiscPool.hpp"
#include "DiscWriteHandler.hpp"
#include "BufferFileLease.hpp"
#include <condition_variable>
#include <mutex>

class ClientSessionHandler {
public:
    ClientSessionHandler(BufferPool* BufferPool, DiscPool* discPool);
    ~ClientSessionHandler();

    void newConnection(TcpConnection &&tcpConn);
    void process();

    void discWriteCompleted();

private:
    TcpConnection tcpConn_;
    BufferPool* bufferPool_;
    DiscPool* discPool_;
    // BufferF

    std::mutex discWriteMutex_;
    std::condition_variable discWriteCV_;
    int completedDiscWrites_;

    std::vector<WriteJob> write_job_storage_;
    std::vector<FileData> file_chunks_;
    std::vector<void*> buffer_chunks_;

    void processUploadRequest(InitialUploadMetaData& metaData);
};