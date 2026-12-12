#pragma once
#include <cstdint>

struct InitialUploadMetaData {
    uint32_t file_name_size;
    uint64_t file_size;
    char file_name[32];
};

struct InitialUploadReply {
    uint32_t number_of_chunks;
};

struct UploadChunkHeader {
    uint32_t chunk_number;
};