add_library(
    protocol_lib
    Protocol.cpp
)

target_include_directories(
    protocol_lib
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/common
)
