
add_library(module_control STATIC
    src/module_control.cpp
)

target_include_directories(module_control PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(module_control PRIVATE
    trainman_common
)
target_compile_features(module_control PUBLIC
    cxx_std_23
)
