#pragma once
#include <cstdint>
#include <array>
#include "train_semaphore.h"
#include "networking_primitives.h"
namespace trainman
{
    enum class message_enum : std::uint32_t
    {
        undefined = 0,
        // test command; Any part of the system can send hello message and it's echoed back
        hello = 1,
        // request to monitor state of module; Sent by orchestrator. Module sends sensor states,
        // logs and heartbeats to the monitoring client. Only one monitoring client per server
        // is supported. Note: Monitoring is not indefinite; Mesage needs to be sent in regular intervals
        // as a "keep alive"
        monitor = 2, 
        // heartbeat message 
        heartbeat = 3,
        // Sent by monitored module as a notice that (unless further "monitor" message is received), monitoring
        // (sending status updates) will soon cease
        monitor_expiry_notice = 4,
        // configure module (module boots up stateless, each with the same firmware image and no sto)
        configure_module = 4, 
        // command to set a single light on a single semaphore
        set_train_semaphore = 10,

        // entire state of a semaphore (single or a set?)
        train_semaphore_status = 11,
        ir_sensor_status = 12,
    };


    struct message_hello
    {
        char str[10];
    } __attribute__((packed));

    struct message_monitor
    {

    } __attribute__((packed));

    struct message_heartbeat
    {
        uint32_t heartbeat_ctr;
    } __attribute__((packed));

    struct message_monitor_expiry_notice
    {

    } __attribute__((packed));

    struct message_configure_module
    {

    } __attribute__((packed));

    struct message_set_train_semaphore
    {
    public:
        message_set_train_semaphore() {}
        message_set_train_semaphore(uint32_t _train_semaphore_id, train_semaphore_light_color _color,
                                    train_semaphore_light_state _state)
            : train_semaphore_id(to_from_wire(_train_semaphore_id)),
              color_id((uint8_t)_color),
              state_id(_state.get_state() ? 1 : 0)
        {
        }

        uint32_t get_semaphore_id() const { return to_from_wire(train_semaphore_id); }
        train_semaphore_light_color get_light_color() const
        {
            return (train_semaphore_light_color)color_id;
        }
        train_semaphore_light_state get_light_state() const
        {
            train_semaphore_light_state result;
            result.set_state(state_id != 0);
            return result;
        }

    private:
        uint32_t train_semaphore_id;
        uint8_t color_id;
        uint8_t state_id;
    } __attribute__((packed));

    struct message_train_semaphore_status
    {
    public:
        message_train_semaphore_status() {}

    private:
        struct
        {
            uint32_t train_semaphore_id;
            uint8_t color_id;
            uint8_t state_id;
        } lights[3];
    } __attribute__((packed));

    struct message_ir_sensor_status {

    } __attribute__((packed));

    union message_union
    {
        message_union() {}
        std::array<uint8_t, 192> padding{}; // 64 * 3
        message_hello hello;
        message_monitor monitor;
        message_heartbeat heartbeat;
        message_monitor_expiry_notice monitor_expiry_notice;
        message_configure_module configure_module;
        message_set_train_semaphore set_train_semaphore;
        message_train_semaphore_status train_semaphore_status;
        message_ir_sensor_status ir_sensor_status;
    } __attribute__((packed));
}
