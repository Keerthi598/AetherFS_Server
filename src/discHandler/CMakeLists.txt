add_library(
    disc_handler
    DiscPool.cpp
    DiscWriteHandler.cpp
)

find_library(LIBURING_LIBRARIES NAMES uring REQUIRED)
find_path(LIBURING_INCLUDE_DIRS NAMES liburing.h REQUIRED)

target_include_directories(
    disc_handler
    PUBLIC
        ${CMAKE_SOURCE_DIR}/include/discHandler
        ${LIBURING_INCLUDE_DIRS}
)

target_link_libraries(
    disc_handler
    PRIVATE
        ${LIBURING_LIBRARIES}
        worker_threads
)


