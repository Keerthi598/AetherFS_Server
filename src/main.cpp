#include "SQLiteMetaDataStore.hpp"
#include "BufferPool.hpp"
#include "NetworkServer.hpp"
#include <iostream>
#include <memory>
#include <filesystem>

constexpr uint16_t SERVER_PORT = 45000;
constexpr int BUFFER_POOL_SIZE = 10;


int main() {
    std::cout << "Hello World!\n";
    // std::unique_ptr<IMetadataStore> store = 
    //     std::make_unique<SQLiteMetaDataStore>("test.db");
    // std::unique_ptr<IMetadataStore> store = 
    //     std::make_unique<SQLiteMetaDataStore>(Paths::DATABASE_PATH);
    // bool success = store->add_file_record("hello_world.txt", 1024);

    // if (success) {
    //     std::cout << "Successfully wrote record to SQLite\n";
    // }

    // NetworkServer server{45000};
    // server.start();

    BufferPool bufferPool(BUFFER_POOL_SIZE);
    auto res = bufferPool.pre_llocate();

    if (res && *res == BufferPool::Errors::MMAP_FAILED) {
        std::cout << "MMap Failed\n";
        return 0;
    }

    NetworkServer server(SERVER_PORT, &bufferPool);
    server.start();

    return 0;
}

