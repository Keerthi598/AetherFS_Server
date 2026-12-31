#include "SQLiteMetaDataStore.hpp"
#include "BufferPool.hpp"
#include "DiscPool.hpp"
#include "NetworkServer.hpp"
#include "MetricsCollection.hpp"
#include <iostream>
#include <memory>
#include <filesystem>
#include <unordered_map>
#include <cstring>

constexpr uint16_t SERVER_PORT = 45000;
constexpr int BUFFER_POOL_SIZE = 2000;
constexpr int DISC_POOL_SIZE = 2000;

int main() {
    SQLiteMetaDataStore db(Paths::DATABASE_PATH);
    MetricsCollection::getInstance();

    BufferPool bufferPool(BUFFER_POOL_SIZE);
    auto res_buffer_pool_allocate = bufferPool.pre_llocate();
    if (res_buffer_pool_allocate && 
        *res_buffer_pool_allocate == BufferPool::Errors::MMAP_FAILED) {
        std::cout << "[Buffer Pool] MMap Failed\n";
        return 0;
    }


    DiscPool discPool(DISC_POOL_SIZE);
    auto res_disc_pool_allocate = discPool.pre_allocate();
    if (res_disc_pool_allocate) {
        if (*res_disc_pool_allocate == DiscPool::Errors::FILE_OPEN_FAILED) {
            std::cout << "[Disc Pool] Filed to Open File\n";
        }
        else if (*res_disc_pool_allocate == DiscPool::Errors::MMAP_FAILED) {
            std::cout << "[Disc Pool] MMap Failed\n";
        }
        return 0;
    }
    

    NetworkServer server(SERVER_PORT, &bufferPool, &discPool);
    server.start();

    MetricsCollection::getInstance().printMetrics();

    return 0;
}

