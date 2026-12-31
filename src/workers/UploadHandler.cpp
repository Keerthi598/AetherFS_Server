#include "UploadHandler.hpp"
#include "DiscWriteHandler.hpp"
#include "ClientSessionHandler.hpp"
#include <iostream>
#include <cstring>


constexpr size_t PROJECT_PAGE_SIZE = 4 * 1024 * 1024;

uint32_t UploadHandler::get_chunks(
    InitialUploadMetaData &metaData, 
    InitialUploadReply &reply) {
    
    auto temp = metaData.file_size;
    temp /= PROJECT_PAGE_SIZE;
    reply.number_of_chunks = temp;
    
    temp = metaData.file_size;
    temp %= PROJECT_PAGE_SIZE;
    if (temp > 0)
        ++reply.number_of_chunks;
    else
        temp = PROJECT_PAGE_SIZE;
    
    return temp;
}

void UploadHandler::reply_to_request(
    InitialUploadReply &reply, 
    TcpConnection &connection) {
    
    Protocol::Upload::SerializedResponse reply_to_be_sent{};
    Protocol::Upload::serializeResponse(reply_to_be_sent, reply);
    int send_result = connection.sendData(
        reinterpret_cast<char*>(reply_to_be_sent.data()), 
        reply_to_be_sent.size()
    );

    if (send_result == -1) {
        // Error Handling
        std::cout << "Something Went Wrong UploadHandler\n";
        return;
    }

    return;
}


void UploadHandler::send_upload_complete_ack(TcpConnection &connection, Protocol::Upload::Response_From_Server response) {
    Protocol::Upload::SerializedEndResponse reply_to_be_sent{};
    Protocol::Upload::serializeEndResponse(reply_to_be_sent, response);

    int send_result = connection.sendData(
        reinterpret_cast<char*>(reply_to_be_sent.data()), 
        reply_to_be_sent.size()
    );

    if (send_result == -1) {
        // Error Handling
        std::cout << "Something Went Wrong UploadHandler\n";
        return;
    }

    return;
}

bool UploadHandler::upload_loop(
    uint32_t number_of_chunks, 
    uint32_t last_chunk,
    TcpConnection &connection, 
    std::vector<void *> &buffer_chunks, 
    std::vector<FileData> &disc_chunks,
    std::vector<WriteJob> &write_jobs,
    ClientSessionHandler* sessionHandler
) {

    Protocol::Upload::SerializedChunkHeader chunk_header_received{};
    UploadChunkHeader chunk_header_data{};
    uint32_t total_errors{};

    // Get all data, and add it here
    // Fetch Loop
    for (uint32_t current_chunk = 0; current_chunk < number_of_chunks; ++current_chunk) {
        connection.readData(
            reinterpret_cast<char*>(chunk_header_received.data()), 
            chunk_header_received.size()
        );

        Protocol::Upload::deserializeChunkHeader(
            chunk_header_received, 
            chunk_header_data
        );

        if (chunk_header_data.chunk_number != current_chunk) {
            // ERROR HANDLING
            std::cout << "The chunk number has a mismatch\n";
            return false;
        }

        int length = (current_chunk == number_of_chunks - 1) ? static_cast<int>(last_chunk) : static_cast<int>(PROJECT_PAGE_SIZE);
        int process = connection.readData(
            reinterpret_cast<char*>(buffer_chunks[current_chunk]), 
            length
        );

        if (process == -1) {
            
            return false;
        }

        write_jobs[current_chunk].dest_fd_ = disc_chunks[current_chunk].file_fd_;
        write_jobs[current_chunk].src_buffer_ = reinterpret_cast<char*>(buffer_chunks[current_chunk]);
        write_jobs[current_chunk].total_bytes_ = length;
        write_jobs[current_chunk].remaining_bytes_ = length;
        write_jobs[current_chunk].offset_ = 0;
        write_jobs[current_chunk].originiating_session_ = sessionHandler;
        write_jobs[current_chunk].start_time = std::chrono::steady_clock::now();

        DiscWriteHandler::getInstance().submitFileWrite(write_jobs[current_chunk]);
    }

    return true;
}

