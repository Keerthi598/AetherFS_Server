#pragma once
#include <cstdint>

struct InitialUploadMetaData {
    uint32_t file_name_size;
    uint64_t file_size;
    char file_name[32];
};

struct InitalUploadReply {
    
};