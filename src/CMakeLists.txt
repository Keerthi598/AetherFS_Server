add_subdirectory(common)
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