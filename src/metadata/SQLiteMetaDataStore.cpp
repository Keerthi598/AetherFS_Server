#include "SQLiteMetaDataStore.hpp"
#include <memory>
#include <iostream>

SQLiteMetaDataStore::SQLiteMetaDataStore(const std::string& db_path) : db_(nullptr) {
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "Error opening database: " << sqlite3_errmsg(db_) << "\n";
    } 
    else {
        // const char* sql = "CREATE TABLE IF NOT EXISTS files ("
        //                   " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        //                   " filename TEXT NOT NULL,"
        //                   " size INTEGER NOT NULL);";

        const char* sql = "CREATE TABLE IF NOT EXISTS files ("
                        " id INTEGER PRIMARY KEY,"
                        " name TEXT NOT NULL,"
                        " size_bytes INTEGER NOT NULL CHECK (size_bytes >= 0),"
                        " created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP"
                        " );";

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

    const char* sql = "INSERT INTO files (name, size_bytes) VALUES (?, ?);";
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

// CREATE TABLE files (
//     id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
//     name TEXT NOT NULL,
//     size_bytes BIGINT NOT NULL CHECK (size_bytes >= 0),
//     created_at TIMESTAMPTZ NOT NULL DEFAULT NOW()
// );

// CREATE TABLE file_chunks (
//     file_id BIGINT NOT NULL REFERENCES files(id) ON DELETE CASCADE,
//     chunk_index INTEGER NOT NULL CHECK (chunk_index >= 0),
//     memory_address TEXT NOT NULL,
//     PRIMARY KEY (file_id, chunk_index)
// );

// -- 1. Metadata
// SELECT id, name, size_bytes, created_at
// FROM files
// WHERE id = 101;

// -- 2. Addresses in exact order
// SELECT position, address
// FROM file_addresses
// WHERE file_id = 101
// ORDER BY position ASC;

// SELECT
//     f.id,
//     f.name,
//     f.size_bytes,
//     f.created_at,
//     fa.position,
//     fa.address
// FROM files f
// LEFT JOIN file_addresses fa
//     ON fa.file_id = f.id
// WHERE f.id = 101
// ORDER BY fa.position ASC;

// BEGIN;

// -- 1. Insert file metadata and get the generated file id
// INSERT INTO files (name, size_bytes)
// VALUES ('archive.bin', 10485760)
// RETURNING id;

// -- 2. Bulk insert all addresses in a single statement with their order (say, id = 101)
// INSERT INTO file_addresses (file_id, position, address)
// VALUES
//     (101, 0, 'addr_first'),
//     (101, 1, 'addr_second'),
//     (101, 2, 'addr_third');

// COMMIT;

// struct ChunkEntry {
//     int chunk_index;
//     std::string memory_address;
// };

// void insert_file_chunks(sqlite3* db, long long file_id, const std::vector<ChunkEntry>& chunks) {
//     auto exec_sql = [&](const char* sql) {
//         char* err = nullptr;
//         if (sqlite3_exec(db, sql, nullptr, nullptr, &err) != SQLITE_OK) {
//             std::string msg = err ? err : "SQLite exec error";
//             sqlite3_free(err);
//             throw std::runtime_error(msg);
//         }
//     };

//     exec_sql("BEGIN IMMEDIATE;");

//     const char* insert_sql =
//         "INSERT INTO file_chunks (file_id, chunk_index, memory_address) VALUES (?1, ?2, ?3);";

//     sqlite3_stmt* stmt = nullptr;
//     if (sqlite3_prepare_v2(db, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
//         exec_sql("ROLLBACK;");
//         throw std::runtime_error(sqlite3_errmsg(db));
//     }

//     try {
//         for (const auto& chunk : chunks) {
//             sqlite3_reset(stmt);
//             sqlite3_clear_bindings(stmt);

//             sqlite3_bind_int64(stmt, 1, file_id);
//             sqlite3_bind_int(stmt, 2, chunk.chunk_index);
//             sqlite3_bind_text(stmt, 3, chunk.memory_address.c_str(), -1, SQLITE_TRANSIENT);

//             if (sqlite3_step(stmt) != SQLITE_DONE) {
//                 throw std::runtime_error(sqlite3_errmsg(db));
//             }
//         }

//         sqlite3_finalize(stmt);
//         stmt = nullptr;
//         exec_sql("COMMIT;");
//     } catch (...) {
//         if (stmt) {
//             sqlite3_finalize(stmt);
//         }
//         exec_sql("ROLLBACK;");
//         throw;
//     }
// }