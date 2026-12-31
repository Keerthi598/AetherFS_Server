#include "DiscWriteHandler.hpp"
#include "ClientSessionHandler.hpp"
#include <iostream>

bool DiscWriteHandler::submitFileWrite(WriteJob& job) {
    io_uring_sqe* sqe = io_uring_get_sqe(&ring_);
    if (!sqe) {
        // Submission queue is full; flush CQEs or submit pending SQEs first
        return false;
    }

    const auto chunk = static_cast<unsigned>(job.remaining_bytes_);
    job.is_job = 1956;
    io_uring_prep_write(sqe, job.dest_fd_, job.src_buffer_, chunk, job.offset_);
    io_uring_sqe_set_data(sqe, &job);

    // return true;
    int ret = io_uring_submit(&ring_);
    if (ret < 0) {
        // Something Failed
        return false;
    }

    current_requests_.fetch_add(1, std::memory_order_acq_rel);
    return true;
}

bool DiscWriteHandler::submitFSYNC(WriteJob& job) {
    io_uring_sqe* sqe = io_uring_get_sqe(&ring_);
    if (!sqe) {
        // Submission queue is full; flush CQEs or submit pending SQEs first
        return false;
    }

    io_uring_prep_fsync(sqe, job.dest_fd_, IORING_FSYNC_DATASYNC);
    io_uring_sqe_set_data(sqe, &job);

    int ret = io_uring_submit(&ring_);
    if (ret < 0) {
        // Something Failed
        return false;
    }

    current_requests_.fetch_add(1, std::memory_order_acq_rel);
    return true;
}



void DiscWriteHandler::processCompletions() {
    io_uring_cqe* cqe{nullptr};
    size_t partial_writes{};
    size_t fsycns{};

    while (true) {
        bool stopping = stop_requested_.load(std::memory_order_acquire);
        size_t active = current_requests_.load(std::memory_order_acquire);

        if (active == 0 && stopping)
            break;

        int ret = io_uring_wait_cqe(&ring_, &cqe);
        if (ret < 0) {
            // something went wrong
            return;
        }


        void* curr_data = io_uring_cqe_get_data(cqe);

        if (curr_data == nullptr) {
            io_uring_cqe_seen(&ring_, cqe);
            continue;
        }

        if (static_cast<StopJob*>(curr_data)->is_job == 832) {
            io_uring_cqe_seen(&ring_, cqe);

            continue;
        }

        bool is_fsync = false;

        if (static_cast<FsyncJob*>(curr_data)->is_fsync == 2578) {
            is_fsync = true;
        }

        auto* job = static_cast<WriteJob*>(curr_data);
        const int res = cqe->res;
        io_uring_cqe_seen(&ring_, cqe);

        if (res < 0) {
            // Handle error (-res is positive errno, e.g., EINTR, EAGAIN, ENOSPC)
            // std::cerr << "Write failed at offset " << job->file_offset
            //           << ": " << std::strerror(-res) << "\n";
            continue;
        }

        const auto written = static_cast<size_t>(res);
        if (is_fsync) {
            // Durable Write Complete
            job->end_time = std::chrono::steady_clock::now();
            job->originiating_session_->discWriteCompleted();
            ++fsycns;

        }
        else if (written < job->remaining_bytes_) {
            job->src_buffer_ += written;
            job->offset_ += written;
            job->remaining_bytes_ -= written;
            // ++job->partial_writes_;
            ++partial_writes;

            auto submit_job = submitFileWrite(*job);

            // current_requests_.fetch_add(-1, std::memory_order_acq_rel);
            if (!submit_job) {
                // Error Handling
                // Subimt Failed
                continue;
            }
        }
        else {
            // Write to cache completed
            // Submit FSYNC
            job->is_job = 2578;
            auto submit_job = submitFSYNC(*job);

            if (!submit_job) {
                // Error Handling
                // Subimt Failed
                continue;
            }
            ++fsycns;
        }

        current_requests_.fetch_add(-1, std::memory_order_acq_rel);
        // io_uring_cqe_seen(&ring_, cqe);
    }

    io_uring_queue_exit(&ring_);
    std::cout << "Total Partial Writes: " << partial_writes << "\n";
    std::cout << "Total Fsyncs:         " << fsycns << "\n";
}

void DiscWriteHandler::requestStop() {
    stop_requested_.store(true, std::memory_order_release);

    io_uring_sqe* sqe = io_uring_get_sqe(&ring_);

    io_uring_prep_nop(sqe);
    io_uring_sqe_set_data(sqe, &stopJob_); // or io_uring_sqe_set_data64(...)

    io_uring_submit(&ring_);
}

DiscWriteHandler::DiscWriteHandler()
    : ring_{} {
    int ret = io_uring_queue_init(1024, &ring_, 0);
    if (ret < 0) {
        std::cout << "[DiscWrite Handler] Io_Uring Queue Initiate Failed\n";
    }
}


DiscWriteHandler::~DiscWriteHandler() {
}
