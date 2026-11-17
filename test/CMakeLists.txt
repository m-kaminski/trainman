include(FetchContent)

# Pin a specific GoogleTest release.
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

# Our own tests.
add_executable(trainman_tests
semaphore_test.cpp
datagram_test.cpp
)

target_link_libraries(trainman_tests PRIVATE
    trainman_common
    GTest::gmock_main
)

target_compile_features(trainman_tests PRIVATE
    cxx_std_17
)

# Automatically register individual GoogleTest
# test cases as CTest tests.
include(GoogleTest)

gtest_discover_tests(trainman_tests)