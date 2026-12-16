#include "ClientSessionHandler.hpp"
#include "Protocol.hpp"
#include "UploadHandler.hpp"
#include "DiscWriteHandler.hpp"
#include <iostream>
#include <vector>

constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

ClientSessionHandler::ClientSessionHandler(
    uint16_t sessionHandlerId, 
    BufferPool* bufferPool, 
    DiscPool* discPool)
    : tcpConn_(TcpSocket::adopt(0), sockaddr_in{}),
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
        
        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] File Name      : " << uploadMetaData.file_name << "\n";
        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] File Size      : " << uploadMetaData.file_size << "\n";
        // std::cout << "[Fetched Details ] File Name Size : " << uploadMetaData.file_name_size << "\n";

        processUploadRequest(uploadMetaData);
    }
    else if (requestType == Protocol::RequestType::DOWNLOAD_REQUEST) {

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

    // Fetch X chunks from the lease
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

    UploadHandler::upload_loop(
        reply.number_of_chunks,
        last_chunk,
        tcpConn_,
        buffer_chunks_,
        file_chunks_,
        write_job_storage_,
        this
    );

    {
        std::unique_lock<std::mutex> lock(discWriteMutex_);
        discWriteCV_.wait(lock, [this, reply]() -> bool { return completedDiscWrites_ == reply.number_of_chunks; });

        std::cout << "[Upload Request: Handler " << sessionHandlerId_ << " ] The file has been successfully uploaded (^.^)\n";

        // buffer_chunks_ - To be explicitly returned
        auto return_buffer_chunks = bufferPool_->release(buffer_chunks_, reply.number_of_chunks);
        if (return_buffer_chunks) {
            auto error = return_buffer_chunks.value();
            std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
        }

        // std::cout << "[Client Session] Release was successful (^.^)\n";

        // Update Sqlite
        sqlStore_.addChunkData(std::string(
            metaData.file_name), 
            metaData.file_size,
            reply.number_of_chunks,
            &file_chunks_
        );

        // Do something about the file pointers used - close all of them
        // file_chunks_ - File Pointers to be explicitly cleaned up
        for (auto file : file_chunks_) {
            close(file.file_fd_);
        }

        // Write Job Storage need not be explicitly cleared 
        // As it gets overwritten in file upload handler when creating it
    }

}
