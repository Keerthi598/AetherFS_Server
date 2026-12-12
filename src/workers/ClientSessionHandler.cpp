#include "ClientSessionHandler.hpp"
#include "Protocol.hpp"
#include <iostream>
#include <vector>

constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

ClientSessionHandler::ClientSessionHandler(BufferPool* bufferPool)
    : tcpConn_(TcpSocket::adopt(0), sockaddr_in{}),
      bufferPool_(bufferPool) {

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
    // Tell client to send the file in X chunks
    uint32_t number_of_chunks{};
    auto temp = metaData.file_size;
    temp /= PROJECT_PAGE_SIZE;
    number_of_chunks = temp;
    temp = metaData.file_size;
    temp %= PROJECT_PAGE_SIZE;
    uint32_t last_chunk = temp;
    if (temp > 0)
        ++number_of_chunks;

    InitialUploadReply reply{};
    reply.number_of_chunks = number_of_chunks;
    Protocol::Upload::SerializedResponse reply_to_be_sent{};
    Protocol::Upload::serializeResponse(reply_to_be_sent, reply);
    int send_result = tcpConn_.sendData(reinterpret_cast<char*>(reply_to_be_sent.data()), reply_to_be_sent.size());

    if (send_result == -1) {
        // Error Handling
        return;
    }
    // return;

    // Fetch X chunks from the lease
    // Prep X file destinations
    std::vector<void*> buffer_chunks(number_of_chunks, nullptr);
    auto get_guffer_chunks = bufferPool_->acquire(buffer_chunks, number_of_chunks);
    if (get_guffer_chunks) {
        // Something went wrong
        auto error = get_guffer_chunks.value();
        std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
    }

    Protocol::Upload::SerializedChunkHeader chunk_header_received{};
    UploadChunkHeader chunk_header_data{};
    // Get all data, add it there
    // Fetch Loop
    for (uint32_t current_chunk = 0; current_chunk < number_of_chunks; ++current_chunk) {
        std::cout << "Line 87\n";
        // 1. Get Chunk Header
        tcpConn_.readData(reinterpret_cast<char*>(chunk_header_received.data()), chunk_header_received.size());
        
        // 2. Deserialize
        Protocol::Upload::deserializeChunkHeader(chunk_header_received, chunk_header_data);

        // 3. Compare chunk Header value to the current chunk
        if (chunk_header_data.chunk_number != current_chunk) {
            // ERROR HANDLING
            std::cout << "The chunk number has a mismatch\n";
            return;
        }

        // 4. Write chunk data to the buffer
        int length = (current_chunk == number_of_chunks - 1) ? static_cast<int>(last_chunk) : static_cast<int>(PROJECT_PAGE_SIZE);
        tcpConn_.readData(reinterpret_cast<char*>(buffer_chunks[current_chunk]), length);

        // for (int i = 0; i < last_chunk; ++i) {
        //     std::cout << static_cast<char*>(buffer_chunks[current_chunk])[i];
        // }

        // 5. Put the buffer data into the pre-allocated fixed permament storage
    }

    // Update Sqlite

    // Return successful message


    // Return the allocated buffer pages back to the buffer pool
    get_guffer_chunks = bufferPool_->release(buffer_chunks, number_of_chunks);
    if (get_guffer_chunks) {
        // Something went wrong
        auto error = get_guffer_chunks.value();
        std::cout << "Something went wrong " << static_cast<int>(error) << "\n";
    }






    // 1. Find number of chunks including last chunk
    // 2. Send number of chunks to client
    // 3. Fetch the buffer chunks
    // 4. Fetch the disc chunks
    // 5. Fetch Loop along with disc write
    // 6. Update SQlite
    // 7. Return buffer chunks
}
