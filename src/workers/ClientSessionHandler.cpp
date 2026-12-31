#include "ClientSessionHandler.hpp"
#include "Protocol.hpp"
#include "UploadHandler.hpp"
#include "DiscWriteHandler.hpp"
#include "MetricsCollection.hpp"
#include <iostream>
#include <vector>
#include <chrono>

constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

ClientSessionHandler::ClientSessionHandler(
    uint16_t sessionHandlerId, 
    BufferPool* bufferPool, 
    DiscPool* discPool)
    : tcpConn_(TcpSocket::adopt(-1), sockaddr_in{}),
      bufferPool_(bufferPool),
      discPool_(discPool),
      buffer_chunks_(100, nullptr),
      file_chunks_(100),
      write_job_storage_(100),
      sqlStore_(Paths::DATABASE_PATH),
      sessionHandlerId_(sessionHandlerId) {

}

ClientSessionHandler::~ClientSessionHandler() {
    tcpConn_.closeConnection();
}

void ClientSessionHandler::newConnection(TcpConnection &&tcpConn) {
    tcpConn_ = std::move(tcpConn);
}

void ClientSessionHandler::process() {
    // Fetch data
    std::array<uint8_t, Protocol::INITIAL_PACKET_SIZE> incoming_data_buffer{};
    tcpConn_.readData(reinterpret_cast<char*>(incoming_data_buffer.data()), Protocol::INITIAL_PACKET_SIZE);

    // Demultiplex
    Protocol::RequestType requestType = Protocol::demultiplexInitialRequest(incoming_data_buffer.data());

    // Hand it over to the right handler
    if (requestType == Protocol::RequestType::UPLOAD_REQUEST) {
        InitialUploadMetaData uploadMetaData{};
        Protocol::Upload::deserialize(uploadMetaData, incoming_data_buffer.data());
        
        // std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] File Name      : " << uploadMetaData.file_name << "\n";

        processUploadRequest(uploadMetaData);
    }
    else if (requestType == Protocol::RequestType::DOWNLOAD_REQUEST) {

    }
    else if (requestType == Protocol::RequestType::ERROR) {
        // std::cout << "[Request] Error\n";
        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " FD: " << tcpConn_.getSocket() << " ] File Error\n";
    }
}

void ClientSessionHandler::discWriteCompleted() {
    {
        std::unique_lock<std::mutex> lock(discWriteMutex_);
        ++completedDiscWrites_;
    }

    discWriteCV_.notify_all();
}

void ClientSessionHandler::processUploadRequest(InitialUploadMetaData& metaData) {
    completedDiscWrites_ = 0;

    InitialUploadReply reply{};
    uint32_t last_chunk = UploadHandler::get_chunks(metaData, reply);
    UploadHandler::reply_to_request(reply, tcpConn_);

    if (buffer_chunks_.size() < reply.number_of_chunks) {
        buffer_chunks_.resize(reply.number_of_chunks);
        file_chunks_.resize(reply.number_of_chunks);
        write_job_storage_.resize(reply.number_of_chunks);
    }

    // Prep X file destinations
    auto get_guffer_chunks = bufferPool_->acquire(buffer_chunks_, reply.number_of_chunks);
    if (get_guffer_chunks) {
        // Something went wrong
        auto error = get_guffer_chunks.value();
        std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
        return;
    }

    auto get_disc_chunks = discPool_->acquire(file_chunks_, reply.number_of_chunks);
    if (get_disc_chunks) {
        // Something went wrong
        auto error = get_disc_chunks.value();
        std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
        return;
    }

    auto start_upload_loop = std::chrono::steady_clock::now();

    bool loop_complete = UploadHandler::upload_loop(
        reply.number_of_chunks,
        last_chunk,
        tcpConn_,
        buffer_chunks_,
        file_chunks_,
        write_job_storage_,
        this
    );

    if (!loop_complete) {
        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " FD: " << tcpConn_.getSocket() << " ] File Error\n";
    }

    auto upload_loop_completed = std::chrono::steady_clock::now();

    {
        std::unique_lock<std::mutex> lock(discWriteMutex_);
        discWriteCV_.wait(lock, [this, reply]() -> bool { return completedDiscWrites_ == reply.number_of_chunks; });

        auto disc_writes_completed = std::chrono::steady_clock::now();

        UploadHandler::send_upload_complete_ack(tcpConn_, Protocol::Upload::Response_From_Server::SUCCESS);

        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " FD: " << tcpConn_.getSocket() << " ] The file has been successfully uploaded (^.^)\n";

        // buffer_chunks_ - To be explicitly returned
        auto return_buffer_chunks = bufferPool_->release(buffer_chunks_, reply.number_of_chunks);
        if (return_buffer_chunks) {
            auto error = return_buffer_chunks.value();
            std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
        }


        // Update Sqlite
        auto start_sql_writes = std::chrono::steady_clock::now();

        sqlStore_.addChunkData(std::string(
            metaData.file_name), 
            metaData.file_size,
            reply.number_of_chunks,
            &file_chunks_
        );

        auto end_sql_writes = std::chrono::steady_clock::now();



        // Do something about the file pointers used - close all of them
        // file_chunks_ - File Pointers to be explicitly cleaned up
        for (auto file : file_chunks_) {
            close(file.file_fd_);
        }

        tcpConn_.closeConnection();

        // Write Job Storage need not be explicitly cleared 
        // As it gets overwritten in file upload handler when creating it
        MetricsCollection::getInstance().addMetrics(&write_job_storage_, reply.number_of_chunks);


        auto upload_loop_time = std::chrono::duration_cast<std::chrono::microseconds>(upload_loop_completed - start_upload_loop);
        auto time_for_disc_writes_post_last_upload = std::chrono::duration_cast<std::chrono::microseconds>(disc_writes_completed - upload_loop_completed);        
        auto time_sql_write = std::chrono::duration_cast<std::chrono::microseconds>(end_sql_writes - start_sql_writes);

        // std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] Upload Time Loop   " << upload_loop_time << "\n";
        // std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] Last Upload Disc   " << time_for_disc_writes_post_last_upload << "\n";
        // std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] SQL Write          " << time_sql_write << "\n";
    }

}
