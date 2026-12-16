find_package(SQLite3 REQUIRED)

add_library(sqlite_metadata
    SQLiteMetaDataStore.cpp
)

target_include_directories(
    sqlite_metadata
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/metadata
)

target_link_libraries(
    sqlite_metadata 
    PRIVATE 
        SQLite::SQLite3
    PUBLIC
        disc_handler
)