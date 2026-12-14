#pragma once
#include "Protocol.hpp"
#include "TcpConnection.hpp"
#include "BufferPool.hpp"
#include "DiscPool.hpp"

struct WriteJob;
class ClientSessionHandler;

namespace UploadHandler {
// 1. Find number of chunks including last chunk
// 2. Send number of chunks to client
// 3. Fetch the buffer chunks
// 4. Fetch the disc chunks
// 5. Fetch Loop along with disc write
// 6. Update SQlite
// 7. Return buffer chunks

uint32_t get_chunks(
    InitialUploadMetaData& metaData, 
    InitialUploadReply& reply
);

void reply_to_request(
    InitialUploadReply& reply, 
    TcpConnection& connection
)
;
// void fetch_buffer_chunks() Should be in ClientSession Handler
// void fetch_disc_chunks() Should be in Client SessionHandler

void upload_loop(
    uint32_t number_of_chunks,
    uint32_t last_chunk,
    TcpConnection& connection,
    std::vector<void*>& buffer_chunks,
    std::vector<FileData> &disc_chunks,
    std::vector<WriteJob> &write_jobs,
    ClientSessionHandler* sessionHandler
);

};