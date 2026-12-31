#pragma once
#include "SharedTypes.hpp"
#include <array>
#include <cstddef>

namespace Protocol {
    constexpr uint16_t PROTOCOL_MAGIC_NUMBER = 19010;

    constexpr size_t INITIAL_PACKET_SIZE = 48;
    enum class RequestType : uint8_t {
        UPLOAD_REQUEST,
        DOWNLOAD_REQUEST,
        ERROR
    };

    RequestType demultiplexInitialRequest(uint8_t* data);

    namespace Upload {
        constexpr uint16_t INITIATE_UPLOAD_MAGIC_NUMBER = 19010;
        constexpr uint16_t INITIATE_UPLOAD_REQUEST = 1;
        constexpr size_t INITIATE_UPLOAD_PACKET_SIZE = 48;

        constexpr size_t INITIATE_UPLOAD_RESPONSE_PACKET_SIZE = 8;
        constexpr size_t INITAITE_CHUNK_HEADER_PACKET_SIZE = 6;

        constexpr size_t UPLOAD_END_ACK_PACKET_SIZE = 4;

        enum class Response_From_Server : uint16_t {
            SERVER_ERROR = 0,
            READY_FOR_UPLOAD = 1,
            FILE_TOO_LARGE = 2,
            SUCCESS = 3,
            FAILURE = 4
        };

        using SerializedResponse = std::array<uint8_t, INITIATE_UPLOAD_RESPONSE_PACKET_SIZE>;
        using SerializedChunkHeader = std::array<uint8_t, INITAITE_CHUNK_HEADER_PACKET_SIZE>;
        using SerializedEndResponse = std::array<uint8_t, UPLOAD_END_ACK_PACKET_SIZE>;

        void deserialize(InitialUploadMetaData &dest, uint8_t *src);
        void serializeResponse(SerializedResponse &serialize_buffer, InitialUploadReply &data);
        void deserializeChunkHeader(SerializedChunkHeader &serialize_buffer, UploadChunkHeader &data);
        void serializeEndResponse(SerializedEndResponse &serialize_buffer, Response_From_Server data);
    }
}