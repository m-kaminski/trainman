add_library(trainman_common STATIC
src/train_semaphore.cpp
src/datagram.cpp
src/networking_primitives.cpp
)

target_include_directories(trainman_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(trainman_common PUBLIC
    cxx_std_23
)
