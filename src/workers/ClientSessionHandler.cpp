#include "ClientSessionHandler.hpp"
#include "Protocol.hpp"
#include "UploadHandler.hpp"
#include <iostream>
#include <vector>

constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

ClientSessionHandler::ClientSessionHandler(BufferPool* bufferPool, DiscPool* discPool)
    : tcpConn_(TcpSocket::adopt(0), sockaddr_in{}),
      bufferPool_(bufferPool),
      discPool_(discPool) {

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
        
        std::cout << "[Fetched Details ] File Name      : " << uploadMetaData.file_name << "\n";
        std::cout << "[Fetched Details ] File Size      : " << uploadMetaData.file_size << "\n";
        std::cout << "[Fetched Details ] File Name Size : " << uploadMetaData.file_name_size << "\n";

        processUploadRequest(uploadMetaData);
    }
    else if (requestType == Protocol::RequestType::DOWNLOAD_REQUEST) {

    }
}

void ClientSessionHandler::processUploadRequest(InitialUploadMetaData& metaData) {
    InitialUploadReply reply{};
    uint32_t last_chunk = UploadHandler::get_chunks(metaData, reply);
    UploadHandler::reply_to_request(reply, tcpConn_);

    // Fetch X chunks from the lease
    // Prep X file destinations
    std::vector<void*> buffer_chunks(reply.number_of_chunks, nullptr);
    auto get_guffer_chunks = bufferPool_->acquire(buffer_chunks, reply.number_of_chunks);
    if (get_guffer_chunks) {
        // Something went wrong
        auto error = get_guffer_chunks.value();
        std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
        return;
    }

    std::vector<FileData> file_chunks(reply.number_of_chunks);
    auto get_disc_chunks = discPool_->acquire(file_chunks, reply.number_of_chunks);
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
        buffer_chunks,
        file_chunks
    );

    auto return_buffer_chunks = bufferPool_->release(buffer_chunks, reply.number_of_chunks);

    // 1. Find number of chunks including last chunk
    // 2. Send number of chunks to client
    // 3. Fetch the buffer chunks
    // 4. Fetch the disc chunks
    // 5. Fetch Loop along with disc write
    // 6. Update SQlite
    // 7. Return buffer chunks
}
