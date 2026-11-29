#include "SQLiteMetaDataStore.hpp"
#include <memory>
#include <iostream>

SQLiteMetaDataStore::SQLiteMetaDataStore(const std::string& db_path) : db_(nullptr) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "Error opening database: " << sqlite3_errmsg(db_) << "\n";
    } 
    else {
        const char* sql = "CREATE TABLE IF NOT EXISTS files ("
                          " id INTEGER PRIMARY KEY AUTOINCREMENT,"
                          " filename TEXT NOT NULL,"
                          " size INTEGER NOT NULL);";

        char* err_msg = nullptr;
        if (sqlite3_exec(db_, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
            std::cerr << "SQL error: " << err_msg << "\n";
            sqlite3_free(err_msg);
        }
    }
}

SQLiteMetaDataStore::~SQLiteMetaDataStore() {
    if (db_) {
        sqlite3_close(db_);
    }
}

bool SQLiteMetaDataStore::add_file_record(const std::string &filename, int size) {
    if (!db_) return false;

    const char* sql = "INSERT INTO files (filename, size) VALUES (?, ?);";
    sqlite3_stmt* stmt = nullptr;
    
    if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db_) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, filename.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, size);

    bool success = true;
    if (sqlite3_step(stmt) != SQLITE_DONE) {
        std::cerr << "Execution failed: " << sqlite3_errmsg(db_) << "\n";
        success = false;
    }

    sqlite3_finalize(stmt);
    return success;
}