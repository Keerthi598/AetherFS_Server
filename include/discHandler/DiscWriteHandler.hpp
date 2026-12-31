#pragma once
#include <liburing.h>
#include <atomic>
#include <chrono>

class ClientSessionHandler;

struct WriteJob {
    int is_job{1956};
    int dest_fd_;
    char* src_buffer_;

    size_t total_bytes_;
    size_t remaining_bytes_;

    off_t offset_;

    // std::chrono::microseconds time_{0};
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    // uint64_t partial_writes_{};
    ClientSessionHandler* originiating_session_;
};

struct StopJob {
    int is_job{832};
};

struct FsyncJob {
    int is_fsync{2578};
};

class DiscWriteHandler {
public:
    bool submitFileWrite(WriteJob& job);
    void processCompletions();

    void requestStop();

    static DiscWriteHandler& getInstance() {
        static DiscWriteHandler discWriteHandler_{};

        return discWriteHandler_;
    }

    DiscWriteHandler(const DiscWriteHandler& other) = delete;
    DiscWriteHandler& operator=(const DiscWriteHandler& other) = delete;
    DiscWriteHandler(const DiscWriteHandler&& other) = delete;
    DiscWriteHandler& operator=(const DiscWriteHandler&& other) = delete;

private:
    io_uring ring_;

    std::atomic<int> current_requests_{0};
    std::atomic<bool> stop_requested_{false};

    StopJob stopJob_{};

    DiscWriteHandler();
    ~DiscWriteHandler();

    bool submitFSYNC(WriteJob& job);
};