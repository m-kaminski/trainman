#pragma once
#include <cstdint>
#include <array>

namespace trainman
{
    enum class message_enum : std::uint32_t
    {
        undefined = 0,
        hello = 1,
        set_train_semaphore = 10,
    };

    struct hello_struct
    {
        char str[10];
    } __attribute__((packed));

    struct set_train_semaphore_struct
    {
        uint32_t train_semaphore_id;
        uint8_t color_id;
        uint8_t state_id;
    } __attribute__((packed));

    union message_union
    {
        std::array<uint8_t, 192> padding{}; // 64 * 3
        hello_struct hello;
        set_train_semaphore_struct set_train_semaphore;
    } __attribute__((packed));
}