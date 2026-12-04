#include "Protocol.hpp"
#include <bit>
#include <algorithm>
#include <cstring>

template <typename T>
T byteswap(T value) {
    static_assert(std::is_integral_v<T>);
    auto bytes = std::bit_cast<std::array<std::byte, sizeof(T)>>(value);
    std::reverse(bytes.begin(), bytes.end());
    return std::bit_cast<T>(bytes);
}

template <typename T>
T copy_from_big_endian(uint8_t* src) {
    static_assert(std::is_integral_v<T>);
    T dest{};
    std::memcpy(&dest, src, sizeof(T));
    
    if constexpr(std::endian::little == std::endian::native) 
        dest = byteswap<T>(dest);

    return dest;
}

auto Protocol::demultiplexInitialRequest(uint8_t *data) -> RequestType
{
    uint16_t magic_number = copy_from_big_endian<uint16_t>(data);
    uint16_t request = copy_from_big_endian<uint16_t>(data + sizeof(uint16_t));

    RequestType reqType;

    switch (request) {
        case Protocol::Upload::INITIATE_UPLOAD_REQUEST:
            // This is Uplaod
            if (magic_number != Protocol::Upload::INITIATE_UPLOAD_MAGIC_NUMBER) {
                // Error Handling
            }
            reqType = RequestType::UPLOAD_REQUEST;
            break;
        
        default:
            //Unkown Type Handling
            break;
    };

    return reqType;
}

void Protocol::Upload::deserialize(InitialUploadMetaData &dest, uint8_t *src) {
    // Incremement Header
    src += sizeof(uint16_t);
    src += sizeof(uint16_t);

    dest.file_name_size = copy_from_big_endian<uint32_t>(src);
    src += sizeof(dest.file_name_size);
    dest.file_size = copy_from_big_endian<uint64_t>(src);
    src += sizeof(dest.file_size);
    memcpy(dest.file_name, src, sizeof(dest.file_name));
}
