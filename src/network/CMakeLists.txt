add_library(
    network_section
    TcpListener.cpp
    TcpSocket.cpp
    TcpConnection.cpp
)

target_include_directories(
    network_section
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/network
)