add_subdirectory(common)
add_subdirectory(bufferHandler)
add_subdirectory(discHandler)
add_subdirectory(metadata)
add_subdirectory(network)
add_subdirectory(workers)
add_subdirectory(server)

add_executable(aether_daemon main.cpp)

target_link_libraries(
    aether_daemon
    PRIVATE
        aether_server
)

target_compile_definitions(
    sqlite_metadata 
    PUBLIC
        DATABASE_DIR="${CMAKE_SOURCE_DIR}/data"
)

target_compile_definitions(
    disc_handler
    PUBLIC
        DISC_SPACE_DIR="${CMAKE_SOURCE_DIR}/data/StoragePool"
)