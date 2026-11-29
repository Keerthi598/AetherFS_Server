#pragma once
#include "IMetadataStore.hpp"
#include <sqlite3.h>
#include <string>

class SQLiteMetaDataStore : public IMetadataStore {
private:
    sqlite3* db_;

public:
    explicit SQLiteMetaDataStore(const std::string& db_path);
    ~SQLiteMetaDataStore() override;

    bool add_file_record(const std::string& filename, int size) override;
};
