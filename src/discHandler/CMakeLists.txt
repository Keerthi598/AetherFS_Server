add_library(
    disc_handler
    DiscPool.cpp
)

target_include_directories(
    disc_handler
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/discHandler
)