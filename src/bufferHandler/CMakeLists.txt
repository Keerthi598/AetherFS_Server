add_library(
    buffer_handler
    BufferPool.cpp
)

target_include_directories(
    buffer_handler
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/bufferHandler
)