#include "ThreadPool.hpp"
#include <iostream>

ThreadPool::ThreadPool(size_t num_threads) {
    if (num_threads == 0)
        num_threads = std::jthread::hardware_concurrency();

    workers_.reserve(num_threads);
    std::cout << "[Thread Pool] " << num_threads << " threads have been created\n";
 
    for (auto i = 0; i < num_threads; ++i)
        workers_.emplace_back(&ThreadPool::worker_task, this);
}

ThreadPool::~ThreadPool() {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        stop_ = true;
    }

    state_change_.notify_all();
}

void ThreadPool::enqueue(TcpConnection conn) {
    {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        if (stop_) {
            // Decide what I will do
        }
        tasks_.push_back(std::move(conn));
        // tasks_.emplace_back(std::move(conn));
    }

    state_change_.notify_all();
}

void ThreadPool::worker_task() {
    while (true) {
        TcpConnection connection(TcpSocket::adopt(0), sockaddr_in{});
        {
            std::unique_lock<std::mutex> lock(queue_mutex_);
            state_change_.wait(lock, [this]() -> bool { return stop_ || !tasks_.empty(); });

            if (stop_ && tasks_.empty()) return;

            // task = std::move
            // std::move(tasks_.front());
            connection = std::move(tasks_.front());
            tasks_.pop_front();
        }
        try {
            connection.readData();
            // do_work()
            // char buff[100];
            // for (int i = 0; i < 100; ++i)
            //     buff[i] = 0;

                // read(connection.)
            

        } catch (error_t e) {
            // Whatever error check I shall do shoudl be in here
        }

    }
}
