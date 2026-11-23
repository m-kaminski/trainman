execute_process(
    COMMAND git rev-parse HEAD
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    OUTPUT_VARIABLE GIT_REVISION
    OUTPUT_STRIP_TRAILING_WHITESPACE
    RESULT_VARIABLE GIT_RESULT
    ERROR_QUIET
)

if(NOT GIT_RESULT EQUAL 0)
    set(GIT_REVISION "unknown")
endif()

add_library(trainman_common STATIC
    src/train_semaphore.cpp
    src/datagram.cpp
    src/networking_primitives.cpp
    src/version.cpp
    src/server.cpp
    src/client.cpp
    src/module.cpp
    src/logger.cpp
    src/display.cpp
)

target_compile_definitions(trainman_common PUBLIC
    TRAINMAN_GIT_REVISION="${GIT_REVISION}"
)

target_compile_definitions(trainman_common PRIVATE
    COMPILER_PATH="${CMAKE_CXX_COMPILER}"
    CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}"
    TRAINMAN_TARGET="${TRAINMAN_TARGET}"
    CMAKE_CXX_COMPILER_TARGET="${CMAKE_CXX_COMPILER_TARGET}"
)


target_include_directories(trainman_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(trainman_common PUBLIC
    cxx_std_23
)
