#pragma once

#include <TcpConnection.hpp>
#include <vector>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <queue>

class BufferPool;
class DiscPool;

class ThreadPool {
public:
    ThreadPool(
        size_t num_thread, 
        BufferPool* bufferPool,
        DiscPool* discPool
    );
    ~ThreadPool();

    void enqueue(TcpConnection conn);

    ThreadPool() = delete;

private:
    void worker_task(uint16_t workerId, BufferPool* bufferPool, DiscPool* discPool);

    bool stop_ = false;
    std::condition_variable state_change_;
    std::mutex queue_mutex_;

    std::deque<TcpConnection> tasks_;
    std::vector<std::jthread> workers_;
};