include(FetchContent)
FetchContent_Declare(
    googleTest
    URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)

FetchContent_MakeAvailable(googleTest)

add_executable(tests_all tests.cpp)

target_link_libraries(
    tests_all
    GTest::gtest_main
)