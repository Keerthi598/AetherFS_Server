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

template <typename T>
void write_to_big_endian(uint8_t*& src, T& dst) {
    static_assert(std::is_integral_v<T>);
    std::memcpy(&dst, src, sizeof(T));

    if constexpr(std::endian::native == std::endian::little)
        dst = byteswap(dst);
    
    src += sizeof(T);
}

template <typename T>
void host_to_network(uint8_t*& _network, T _host) { 
    static_assert(std::is_integral_v<T>);

    if constexpr(std::endian::native == std::endian::little)
        _host = byteswap(_host);

    std::memcpy(_network, &_host, sizeof(T));
    _network += sizeof(T);
}


template <typename T>
void network_to_host(uint8_t*& _network, T& _host) { 
    static_assert(std::is_integral_v<T>);
    std::memcpy(&_host, _network, sizeof(T));

    if constexpr(std::endian::native == std::endian::little)
        _host = byteswap(_host);

    _network += sizeof(T);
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
            reqType = RequestType::ERROR;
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

void Protocol::Upload::serializeResponse(SerializedResponse &serialize_buffer, InitialUploadReply &data) {
    auto dst = serialize_buffer.data();

    host_to_network(dst, Protocol::PROTOCOL_MAGIC_NUMBER);
    host_to_network(dst, static_cast<uint16_t>(Protocol::Upload::Response_From_Server::READY_FOR_UPLOAD));
    host_to_network(dst, data.number_of_chunks);
}

void Protocol::Upload::deserializeChunkHeader(SerializedChunkHeader &serialize_buffer, UploadChunkHeader &data) {
    auto src = serialize_buffer.data();

    uint16_t buffer_magic_number;
    network_to_host(src, buffer_magic_number);
    if (buffer_magic_number != Protocol::PROTOCOL_MAGIC_NUMBER) {
        // Error Handling
    }

    network_to_host(src, data.chunk_number);
}

void Protocol::Upload::serializeEndResponse(SerializedEndResponse &serialize_buffer, Response_From_Server data) {
    auto dst = serialize_buffer.data();

    host_to_network(dst, Protocol::PROTOCOL_MAGIC_NUMBER);
    host_to_network(dst, static_cast<uint16_t>(data));
}
