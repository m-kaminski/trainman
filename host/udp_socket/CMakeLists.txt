
add_library(udp_socket STATIC
    src/udp_socket_client.cpp
)

target_include_directories(udp_socket PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


target_link_libraries(udp_socket PRIVATE
    trainman_common 
)
target_compile_features(udp_socket PUBLIC
    cxx_std_23
)
