add_executable(trainman_cli
src/cli_main.cpp
src/udp_socket_client.cpp
)
add_executable(trainman_orchestrator
src/orchestrator_main.cpp
src/udp_socket_client.cpp
)

target_link_libraries(trainman_cli PRIVATE
    trainman_common
)

target_include_directories(trainman_cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(trainman_orchestrator PRIVATE
    trainman_common
)

target_include_directories(trainman_orchestrator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(trainman_cli PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)