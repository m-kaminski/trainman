add_executable(trainman_cli
src/cli_main.cpp
)

target_link_libraries(trainman_cli PRIVATE
    trainman_common udp_socket
)

target_include_directories(trainman_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(trainman_cli PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_features(trainman_cli PUBLIC
    cxx_std_23
)
