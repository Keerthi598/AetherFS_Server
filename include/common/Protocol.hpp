#pragma once
#include "SharedTypes.hpp"
#include <array>
#include <cstddef>

namespace Protocol {
    constexpr size_t INITIAL_PACKET_SIZE = 48;
    enum class RequestType : uint8_t {
        UPLOAD_REQUEST,
        DOWNLOAD_REQUEST
    };

    RequestType demultiplexInitialRequest(uint8_t* data);

    namespace Upload {
        constexpr uint16_t INITIATE_UPLOAD_MAGIC_NUMBER = 19010;
        constexpr uint16_t INITIATE_UPLOAD_REQUEST = 1;
        constexpr size_t INITIATE_UPLOAD_PACKET_SIZE = 48;

        void deserialize(InitialUploadMetaData &dest, uint8_t *src);
    }
}