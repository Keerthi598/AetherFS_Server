#pragma once
#include "IMetadataStore.hpp"
#include <sqlite3.h>
#include <string>
#include <vector>

struct FileData;

class SQLiteMetaDataStore : public IMetadataStore {
private:
    sqlite3* db_;
    sqlite3* dby_;

public:
    explicit SQLiteMetaDataStore(const std::string& db_path);
    ~SQLiteMetaDataStore() override;

    // bool add_file_record(const std::string& filename, int size) override;
    bool addChunkData(
        std::string file_name, 
        uint64_t file_size, 
        uint32_t number_of_chunks,
        std::vector<FileData>* disc_chunks
    );
    bool initializeDatabase(const std::string& db_path);
};
