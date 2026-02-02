/**
 * @file modbus_rtu.h
 * @brief Modbus RTU Master Implementation for ESP-IDF
 * @author Ye Min Htwe
 * @date 17 January 2026
 */

#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// Modbus function codes
#define MODBUS_FC_READ_HOLDING_REGISTERS    0x03
#define MODBUS_FC_WRITE_SINGLE_REGISTER     0x06

// Configuration
#define MODBUS_UART_NUM         UART_NUM_1
#define MODBUS_TIMEOUT_MS       3000
#define MODBUS_MAX_REGISTERS    12

// Modbus RTU configuration
typedef struct {
    uart_port_t uart_num;
    int tx_pin;
    int rx_pin;
    int rw_pin;              // RS485 direction control pin
    uint32_t baud_rate;
    uint16_t rx_buffer_size;
    uint16_t tx_buffer_size;
} modbus_config_t;

/**
 * @brief Initialize Modbus RTU master
 * @param config Modbus configuration
 * @return ESP_OK on success
 */
esp_err_t modbus_init(const modbus_config_t *config);

/**
 * @brief Calculate Modbus CRC-16
 * @param data Data buffer
 * @param length Data length
 * @return CRC-16 value
 */
uint16_t modbus_calculate_crc(const uint8_t *data, uint8_t length);

/**
 * @brief Read holding registers (function code 0x03)
 * @param slave_addr Slave address
 * @param start_addr Starting register address
 * @param num_regs Number of registers to read
 * @param buffer Buffer to store register values
 * @return ESP_OK on success
 */
esp_err_t modbus_read_holding_registers(uint8_t slave_addr, uint16_t start_addr, 
                                        uint16_t num_regs, uint16_t *buffer);

/**
 * @brief Write single register (function code 0x06)
 * @param slave_addr Slave address
 * @param reg_addr Register address
 * @param value Value to write
 * @return ESP_OK on success
 */
esp_err_t modbus_write_single_register(uint8_t slave_addr, uint16_t reg_addr, uint16_t value);

#ifdef __cplusplus
}
#endif

#endif // MODBUS_RTU_H
