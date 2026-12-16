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
    io_uring_prep_write(sqe, job.dest_fd_, job.src_buffer_, chunk, job.offset_);
    io_uring_sqe_set_data(sqe, &job);

    // return true;
    int ret = io_uring_submit(&ring_);
    if (ret < 0) {
        // Something Failed
        return false;
    }

    // std::cout << "[DiscWrite Handler] A Disc Write Job has been submitted\n";

    current_requests_.fetch_add(1, std::memory_order_acq_rel);
    return true;
}

void DiscWriteHandler::processCompletions() {
    io_uring_cqe* cqe{nullptr};

    while (true) {
        // std::cout << "[DiscWrite Handler] Starting io_uring_loop\n";

        bool stopping = stop_requested_.load(std::memory_order_acquire);
        size_t active = current_requests_.load(std::memory_order_acquire);

        if (active == 0 && stopping)
            break;

        // std::cout << "[DiscWrite Handler] Beginning to wait in the loop\n";

        int ret = io_uring_wait_cqe(&ring_, &cqe);
        if (ret < 0) {
            // something went wrong
            return;
        }

        // std::cout << "[DiscWrite Handler] Something was just received\n";

        void* curr_data = io_uring_cqe_get_data(cqe);

        if (curr_data == nullptr) {
            // std::cout << "[DiscWrite Handler] Empty cqe just dropped in\n";

            io_uring_cqe_seen(&ring_, cqe);
            continue;
        }
        // std::cout << "[DiscWrite Handler] An io_uring Job has been completed\n";

        if (static_cast<StopJob*>(curr_data)->is_job == 832) {
            // std::cout << "[DiscWrite Handler] Disc Write Handler Stop Request Just Came In\n";
            io_uring_cqe_seen(&ring_, cqe);

            continue;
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
        if (written < job->remaining_bytes_) {
            job->src_buffer_ += written;
            job->offset_ += written;
            job->remaining_bytes_ -= written;

            auto submit_job = submitFileWrite(*job);

            // current_requests_.fetch_add(-1, std::memory_order_acq_rel);
            if (!submit_job) {
                // Error Handling
                // Subimt Failed
                continue;
            }
        }
        else {
            // Job Completed
            // Do the Rest
            job->originiating_session_->discWriteCompleted();
        }

        current_requests_.fetch_add(-1, std::memory_order_acq_rel);
        // io_uring_cqe_seen(&ring_, cqe);
    }

    io_uring_queue_exit(&ring_);

    // std::cout << "[DiscWrite Handler] Disc Write Handler Stopped\n";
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
