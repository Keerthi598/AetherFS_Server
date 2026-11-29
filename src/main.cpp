#include "SQLiteMetaDataStore.hpp"
#include "NetworkServer.hpp"
#include <iostream>
#include <memory>

int main() {
    // std::cout << "Hello World!\n";
    // std::unique_ptr<IMetadataStore> store = std::make_unique<SQLiteMetaDataStore>("test.db");
    // bool success = store->add_file_record("hello_world.txt", 1024);

    // if (success) {
    //     std::cout << "Successfully wrote record to SQLite\n";
    // }

    NetworkServer server{45000};

    server.start();
    
    return 0;
}

