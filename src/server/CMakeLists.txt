add_library(
    aether_server
    NetworkServer.cpp
)

target_include_directories(
    aether_server
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/server
)

target_link_libraries(
    aether_server
    PUBLIC
        sqlite_metadata  
        network_section
        worker_threads
        buffer_handler
        disc_handler
)