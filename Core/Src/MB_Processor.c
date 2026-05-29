/*
 * MB_Processor.c
 *
 *  Created on: Jul 12, 2020
 *      Author: Srikanth Chilivery, GauravTale
 */

#include "MB_Processor.h"
#include "nanomodbus.h"
#include "uart_driver.h"
#include "main.h"
#include "log.h"
#include "params.h"
#include <string.h>

// Global Modbus server instance
static nmbs_t nmbs_server;

// Modbus Registers & Bitfields
static uint16_t holding_regs[100];
static uint16_t input_regs[100];
static nmbs_bitfield coils;
static nmbs_bitfield discrete_inputs;

// Variables to simulate sequential reading from the incoming packet
static const uint8_t *rx_packet_ptr = NULL;
static uint16_t rx_packet_left = 0;

// Platform read callback
static int32_t my_nmbs_read(uint8_t* buf, uint16_t count, int32_t byte_timeout_ms, void* arg)
{
    (void)byte_timeout_ms;
    (void)arg;
    uint16_t to_read = count;
    if (to_read > rx_packet_left) {
        to_read = rx_packet_left;
    }
    if (to_read > 0) {
        memcpy(buf, rx_packet_ptr, to_read);
        rx_packet_ptr += to_read;
        rx_packet_left -= to_read;
        return to_read;
    }
    return 0; // Timeout or no data
}

// Platform write callback
static int32_t my_nmbs_write(const uint8_t* buf, uint16_t count, int32_t byte_timeout_ms, void* arg)
{
    (void)byte_timeout_ms;
    (void)arg;
    HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_SET);
    bool success = uart_transmit((uint8_t *)buf, count);
    HAL_GPIO_WritePin(MODE_DE_GPIO_Port, MODE_DE_Pin, GPIO_PIN_RESET);
    if(success)
    {
    	add_log_entry_safe(&logBuffer,__LINE__,__FILE__, "Modbus RTU packet transmitted");
    }

    return success ? count : -1;
}

// Modbus request callbacks
static nmbs_error handle_read_coils(uint16_t address, uint16_t quantity, nmbs_bitfield coils_out, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > NMBS_BITFIELD_MAX) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        bool bit = nmbs_bitfield_read(coils, address + i);
        nmbs_bitfield_write(coils_out, i, bit);
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_read_discrete_inputs(uint16_t address, uint16_t quantity, nmbs_bitfield inputs_out, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > NMBS_BITFIELD_MAX) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        bool bit = nmbs_bitfield_read(discrete_inputs, address + i);
        nmbs_bitfield_write(inputs_out, i, bit);
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_read_holding_registers(uint16_t address, uint16_t quantity, uint16_t* registers_out, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > 100) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t reg_addr = address + i;
        if (reg_addr < 20) {
            registers_out[i] = params_get_holding_reg(reg_addr);
        } else {
            registers_out[i] = holding_regs[reg_addr];
        }
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_read_input_registers(uint16_t address, uint16_t quantity, uint16_t* registers_out, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > 100) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        registers_out[i] = input_regs[address + i];
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_write_single_coil(uint16_t address, bool value, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address >= NMBS_BITFIELD_MAX) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    nmbs_bitfield_write(coils, address, value);
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_write_single_register(uint16_t address, uint16_t value, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address >= 100) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    if (address < 20) {
        if (!params_set_holding_reg(address, value)) {
            return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
        }
    } else {
        holding_regs[address] = value;
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_write_multiple_coils(uint16_t address, uint16_t quantity, const nmbs_bitfield coils_val, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > NMBS_BITFIELD_MAX) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        bool bit = nmbs_bitfield_read(coils_val, i);
        nmbs_bitfield_write(coils, address + i, bit);
    }
    return NMBS_ERROR_NONE;
}

static nmbs_error handle_write_multiple_registers(uint16_t address, uint16_t quantity, const uint16_t* registers, uint8_t unit_id, void* arg)
{
    (void)unit_id;
    (void)arg;
    if (address + quantity > 100) {
        return NMBS_EXCEPTION_ILLEGAL_DATA_ADDRESS;
    }
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t reg_addr = address + i;
        if (reg_addr < 20) {
            if (!params_set_holding_reg(reg_addr, registers[i])) {
                return NMBS_EXCEPTION_ILLEGAL_DATA_VALUE;
            }
        } else {
            holding_regs[reg_addr] = registers[i];
        }
    }
    return NMBS_ERROR_NONE;
}

// Initialize nanoMODBUS server
void MB_Init(void)
{
    memset(holding_regs, 0, sizeof(holding_regs));
    memset(input_regs, 0, sizeof(input_regs));
    nmbs_bitfield_reset(coils);
    nmbs_bitfield_reset(discrete_inputs);

    nmbs_platform_conf platform_conf;
    nmbs_platform_conf_create(&platform_conf);
    platform_conf.transport = NMBS_TRANSPORT_RTU;
    platform_conf.read = my_nmbs_read;
    platform_conf.write = my_nmbs_write;

    nmbs_callbacks callbacks;
    nmbs_callbacks_create(&callbacks);
    callbacks.read_coils = handle_read_coils;
    callbacks.read_discrete_inputs = handle_read_discrete_inputs;
    callbacks.read_holding_registers = handle_read_holding_registers;
    callbacks.read_input_registers = handle_read_input_registers;
    callbacks.write_single_coil = handle_write_single_coil;
    callbacks.write_single_register = handle_write_single_register;
    callbacks.write_multiple_coils = handle_write_multiple_coils;
    callbacks.write_multiple_registers = handle_write_multiple_registers;

    // Load Slave ID from params config
    uint8_t slave_id = get_config_unique_id();
    if (slave_id == 0 || slave_id > 247) {
        slave_id = 1;
    }

    // Create RTU server with configured Slave Address
    nmbs_server_create(&nmbs_server, slave_id, &platform_conf, &callbacks);

    // Disable read timeouts since we trigger poll on packet receipt
    nmbs_set_read_timeout(&nmbs_server, -1);
    nmbs_set_byte_timeout(&nmbs_server, -1);
}

// Write the sensor state to holding reg 0-1, input reg 0-1, coil 0-1, and discrete input 0-1
void MB_SetSensorState(uint8_t state_byte)
{
    uint8_t sensor1_state = (state_byte & 0x01) ? 1 : 0;
    uint8_t sensor2_state = (state_byte & 0x02) ? 1 : 0;

    // Check sensor mode configuration: SENSOR_LIGHT_MODE (1) inverts the signal logic
//    if (params_get_holding_reg(2) == SENSOR_LIGHT_MODE) {
//        sensor1_state = !sensor1_state;
//        sensor2_state = !sensor2_state;
//    }

    holding_regs[20] = sensor1_state;
    holding_regs[21] = sensor2_state;
    input_regs[20] = sensor1_state;
    input_regs[21] = sensor2_state;

    // Sensor 1 Coils & Discrete Inputs at index 20
    if (sensor1_state) {
        nmbs_bitfield_set(coils, 20);
        nmbs_bitfield_set(discrete_inputs, 20);
    } else {
        nmbs_bitfield_unset(coils, 20);
        nmbs_bitfield_unset(discrete_inputs, 20);
    }

    // Sensor 2 Coils & Discrete Inputs at index 21
    if (sensor2_state) {
        nmbs_bitfield_set(coils, 21);
        nmbs_bitfield_set(discrete_inputs, 21);
    } else {
        nmbs_bitfield_unset(coils, 21);
        nmbs_bitfield_unset(discrete_inputs, 21);
    }
}

// Process received Modbus RTU packet
void MB_ProcessRxFrame(const uint8_t *rx_buf, uint16_t length)
{
    rx_packet_ptr = rx_buf;
    rx_packet_left = length;

    nmbs_server_poll(&nmbs_server);

    rx_packet_ptr = NULL;
    rx_packet_left = 0;
}
