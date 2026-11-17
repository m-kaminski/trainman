add_executable(trainman_host
src/main.cpp
src/udp_socket_client.cpp
)

target_link_libraries(trainman_host PRIVATE
    trainman_common
)

target_include_directories(trainman_host PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(trainman_host PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)