#include "SQLiteMetaDataStore.hpp"
#include "BufferPool.hpp"
#include "DiscPool.hpp"
#include "NetworkServer.hpp"
#include <iostream>
#include <memory>
#include <filesystem>
#include <unordered_map>

constexpr uint16_t SERVER_PORT = 45000;
constexpr int BUFFER_POOL_SIZE = 10;
constexpr int DISC_POOL_SIZE = 10;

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

    // std::filesystem::directory_iterator dir_it{Paths::DISC_SPACE_PATH};
    // int count = 0;
    // std::unordered_map<int, int> mp;

    // for (auto x : dir_it) {
    //     ++count;
    //     if (count > 5000)
    //         break;
        
    //     // std::cout << x.path().filename().string().size() << "\n";
    //     int si = x.path().filename().string().size();
    //     if (mp.find(si) == mp.end())
    //         mp[si] = 1;
    //     else
    //         ++mp[si];
    // }
    
    // for (auto i : mp)
    //     std::cout << i.first << " " << i.second << "\n";

    // return 0;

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

    return 0;
}

