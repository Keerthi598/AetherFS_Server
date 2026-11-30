add_library(
    worker_threads
    ThreadPool.cpp
    ClientSessionHandler.cpp
)

target_include_directories(
    worker_threads
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/workers
)

target_link_libraries(
    worker_threads
    PUBLIC
        network_section
)