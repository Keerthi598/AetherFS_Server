#include "ClientSessionHandler.hpp"
#include "Protocol.hpp"
#include <iostream>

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

    // Fetch X chunks from the lease
    // Prep X file destinations

    // Get all data, add it there

    // Update Sqlite

    // Return successful message
}
