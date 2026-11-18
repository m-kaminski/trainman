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

        //
        add_train_semaphore = 12,
        ir_sensor_status = 13,
        add_ir_sensor = 14,


        module_parts = 20,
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
        message_train_semaphore_status(train_semaphore & _semaphore) 
        {
            train_semaphore_id = to_from_wire(_semaphore.get_semaphore_id());
            lights[0].color_id = (uint8_t)train_semaphore_light_color::red;
            lights[0].state_id = _semaphore.get_red().get_state() ? 1 : 0;

            lights[1].color_id = (uint8_t)train_semaphore_light_color::yellow;
            lights[1].state_id = _semaphore.get_yellow().get_state() ? 1 : 0;

            lights[2].color_id = (uint8_t)train_semaphore_light_color::green;
            lights[2].state_id = _semaphore.get_green().get_state() ? 1 : 0;
        }

        uint32_t get_semaphore_id() const { return to_from_wire(train_semaphore_id); }

        // generates new semaphore object from the message data
        train_semaphore get_semaphore() const
        {
            train_semaphore result(get_semaphore_id());
            for (const auto &light : lights)
            {
                result.set_aspect((train_semaphore_light_color)light.color_id, light.state_id != 0);
            }
            return result;
        }
    private:
            uint32_t train_semaphore_id;
        struct
        {
            uint8_t color_id;
            uint8_t state_id;
        } lights[3];
    } __attribute__((packed));

    class message_add_train_semaphore
    {
    public:
        message_add_train_semaphore() {}
        message_add_train_semaphore(uint32_t _train_semaphore_id, uint8_t _i2c_address, uint8_t _i2c_bus, uint8_t _port)
            : train_semaphore_id(to_from_wire(_train_semaphore_id)), i2c_address(_i2c_address), i2c_bus(_i2c_bus), port(_port) {}

        uint32_t get_semaphore_id() const
        {
            return to_from_wire(train_semaphore_id);
        }

        uint8_t get_i2c_address() const { return i2c_address; }
        uint8_t get_i2c_bus() const { return i2c_bus; }
        uint8_t get_port() const { return port; }

    private:
        uint32_t train_semaphore_id;
        uint8_t i2c_address;
        uint8_t i2c_bus;
        uint8_t port;
    }
    __attribute__((packed));

    struct message_ir_sensor_status
    {

    } __attribute__((packed));

    struct message_add_ir_sensor
    {

    } __attribute__((packed));

    struct message_module_parts {
        message_module_parts() : semaphore_count(0), ir_sensor_count(0), scenic_light_count(0), crossing_gate_count(0) {}
        message_module_parts(uint16_t _semaphore_count, uint16_t _ir_sensor_count, uint16_t _scenic_light_count, uint16_t _crossing_gate_count)
            : semaphore_count(to_from_wire(_semaphore_count)), ir_sensor_count(to_from_wire(_ir_sensor_count)), scenic_light_count(to_from_wire(_scenic_light_count)), crossing_gate_count(to_from_wire(_crossing_gate_count)) {}

        uint16_t get_semaphore_count() const { return to_from_wire(semaphore_count); }
        uint16_t get_ir_sensor_count() const { return to_from_wire(ir_sensor_count); }
        uint16_t get_scenic_light_count() const { return to_from_wire(scenic_light_count); }
        uint16_t get_crossing_gate_count() const { return to_from_wire(crossing_gate_count); }

        private:
        uint16_t semaphore_count;
        uint16_t ir_sensor_count;
        uint16_t scenic_light_count;
        uint16_t crossing_gate_count;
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
        message_add_train_semaphore add_train_semaphore;
        message_ir_sensor_status ir_sensor_status;
        message_add_ir_sensor add_ir_sensor;
        message_module_parts module_parts;
    } __attribute__((packed));
}
