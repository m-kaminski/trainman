
add_executable(trainman_orchestrator
src/orchestrator_main.cpp
)

target_link_libraries(trainman_orchestrator PRIVATE
    trainman_common udp_socket
)

target_include_directories(trainman_orchestrator PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(trainman_orchestrator PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

target_compile_features(trainman_orchestrator PUBLIC
    cxx_std_23
)
