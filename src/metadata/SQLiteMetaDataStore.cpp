#include "SQLiteMetaDataStore.hpp"
#include "DiscPool.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>

SQLiteMetaDataStore::SQLiteMetaDataStore(const std::string& db_path) : db_(nullptr) {
    initializeDatabase(db_path);
    
    return;
}

SQLiteMetaDataStore::~SQLiteMetaDataStore() {
    if (db_) {
        sqlite3_close(db_);
    }
}


bool SQLiteMetaDataStore::addChunkData(
    std::string file_name, 
    uint64_t file_size, 
    uint32_t number_of_chunks,
    std::vector<FileData> *disc_chunks)
{
    if (!db_) return false;

    auto exec_sql = [&](const char* sql) {
        char* err = nullptr;
        if (sqlite3_exec(db_, sql, nullptr, nullptr, &err) != SQLITE_OK) {
            std::string msg = err ? err : "SQLite exec error";
            sqlite3_free(err);
            throw std::runtime_error(msg);
        }
    };
    
    exec_sql("BEGIN IMMEDIATE;");

    const char* file_upload_sql = "INSERT INTO files (name, size_bytes) VALUES (?, ?) RETURNING id;;";
    sqlite3_stmt* stmt = nullptr;
    
    if (sqlite3_prepare_v2(db_, file_upload_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db_) << "\n";
        return false;
    }

    sqlite3_bind_text(stmt, 1, file_name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, file_size);
    sqlite3_int64 file_id{0};

    if (sqlite3_step(stmt) == SQLITE_ROW) {
        file_id = sqlite3_column_int64(stmt, 0);
        sqlite3_step(stmt);
    }
    else {
        std::cerr << "File Upload failed: " << sqlite3_errmsg(db_) << "\n";
    }
    sqlite3_finalize(stmt);

    std::cout << "Generated file id: " << static_cast<int64_t>(file_id) << "\n";

    const char* insert_sql =
    "INSERT INTO file_chunks (original_file_id, chunk_index, chunk_name) VALUES (?1, ?2, ?3);";

    stmt = nullptr;
    if (sqlite3_prepare_v2(db_, insert_sql, -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db_) << "\n";
        exec_sql("ROLLBACK;");
        return false;
    }

    try {
        int chunk_index = 0;
        for (FileData& file_data : *disc_chunks) {
            if (chunk_index == number_of_chunks)
                break;

            sqlite3_reset(stmt);
            sqlite3_clear_bindings(stmt);

            sqlite3_bind_int64(stmt, 1, file_id);
            sqlite3_bind_int(stmt, 2, chunk_index);
            sqlite3_bind_text(stmt, 3, file_data.file_name_.data(), -1, SQLITE_TRANSIENT);

            if (sqlite3_step(stmt) != SQLITE_DONE) {
                throw std::runtime_error(sqlite3_errmsg(db_));
            }
            
            ++chunk_index;
        }
    } 
    catch (const std::runtime_error& e) {
        std::cerr << "Error caught: " << e.what() << '\n';
        exec_sql("ROLLBACK;");
        return false;
    }

    sqlite3_finalize(stmt);
    stmt = nullptr;
    exec_sql("COMMIT;");

    return true;
}

bool SQLiteMetaDataStore::initializeDatabase(const std::string &db_path)
{
    if (sqlite3_open(db_path.c_str(), &db_) != SQLITE_OK) {
        std::cerr << "Error opening database: " << sqlite3_errmsg(db_) << "\n";
        return false;
    }

    const char* sql = "CREATE TABLE IF NOT EXISTS files ("
                        " id INTEGER PRIMARY KEY,"
                        " name TEXT NOT NULL,"
                        " size_bytes INTEGER NOT NULL CHECK (size_bytes >= 0),"
                        " created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP"
                        " );"
                      "CREATE TABLE IF NOT EXISTS file_chunks ("
                        " id INTEGER PRIMARY KEY, "
                        " original_file_id INTEGER, "
                        " chunk_index INTEGER, "
                        " chunk_name TEXT NOT NULL "
                        " );"
                        ;

    char* err_msg = nullptr;
    if (sqlite3_exec(db_, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        std::cerr << "SQL error: " << err_msg << "\n";
        sqlite3_free(err_msg);
    }

    // const char* sqlY = "CREATE TABLE IF NOT EXISTS file_chunks ("
    //                     " id INTEGER PRIMARY KEY, "
    //                     " original_file_id INTEGER, "
    //                     " chunk_index INTEGER, "
    //                     " chunk_name TEXT NOT NULL "
    //                     " );";
    // if (sqlite3_exec(db_, sqlY, nullptr, nullptr, &err_msg) != SQLITE_OK) {
    //     std::cerr << "SQL error: " << err_msg << "\n";
    //     sqlite3_free(err_msg);
    // }

    return true;
}
