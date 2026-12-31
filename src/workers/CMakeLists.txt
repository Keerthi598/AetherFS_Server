add_library(
    worker_threads
    ThreadPool.cpp
    ClientSessionHandler.cpp
    UploadHandler.cpp
    MetricsCollection.cpp
)

target_include_directories(
    worker_threads
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/workers
)

target_link_libraries(
    worker_threads
    PUBLIC
        protocol_lib
        network_section
        buffer_handler
        disc_handler
        sqlite_metadata
)