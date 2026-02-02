/**
 * @file solar_pump.h
 * @brief Solar Pump Data Management
 * @author Ye Min Htwe
 * @date 17 January 2026
 */

#ifndef SOLAR_PUMP_H
#define SOLAR_PUMP_H

#include <stdint.h>
#include "esp_err.h"
#include "cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

// Solar pump register indices
typedef enum {
    PUMP_REG_ACTUAL_VOLTAGE = 0,
    PUMP_REG_UNDERVOLTAGE_LIMIT,
    PUMP_REG_OVERVOLTAGE_LIMIT,
    PUMP_REG_ACTUAL_CURRENT,
    PUMP_REG_OVERCURRENT_LIMIT,
    PUMP_REG_INPUT_POWER,
    PUMP_REG_MOTOR_SPEED,
    PUMP_REG_ACTUAL_TEMPERATURE,
    PUMP_REG_OVERHEATING_LIMIT,
    PUMP_REG_WORKING_SPEED,
    PUMP_REG_CONTROL_ALARM,
    PUMP_REG_DEVICE_ADDRESS,
    PUMP_REG_COUNT
} pump_register_t;

// Solar pump data structure
typedef struct {
    uint16_t actual_voltage;
    uint16_t undervoltage_limit;
    uint16_t overvoltage_limit;
    uint16_t actual_current;
    uint16_t overcurrent_limit;
    uint16_t input_power;
    uint16_t motor_speed;
    uint16_t actual_temperature;
    uint16_t overheating_limit;
    uint16_t working_speed;
    uint16_t control_alarm;
    uint16_t device_address;
} solar_pump_data_t;

/**
 * @brief Read all solar pump parameters via Modbus
 * @param slave_addr Modbus slave address
 * @param data Pointer to store pump data
 * @return ESP_OK on success
 */
esp_err_t solar_pump_read_all(uint8_t slave_addr, solar_pump_data_t *data);

/**
 * @brief Write control register
 * @param slave_addr Modbus slave address
 * @param control_value Control value to write
 * @return ESP_OK on success
 */
esp_err_t solar_pump_write_control(uint8_t slave_addr, uint16_t control_value);

/**
 * @brief Create JSON string for single parameter
 * @param reg Register index
 * @param value Register value
 * @return JSON string (must be freed by caller) or NULL on error
 */
char* solar_pump_create_json_single(pump_register_t reg, uint16_t value);

/**
 * @brief Create JSON string for all parameters
 * @param data Pump data structure
 * @return JSON string (must be freed by caller) or NULL on error
 */
char* solar_pump_create_json_all(const solar_pump_data_t *data);

/**
 * @brief Get parameter name string
 * @param reg Register index
 * @return Parameter name string
 */
const char* solar_pump_get_param_name(pump_register_t reg);

#ifdef __cplusplus
}
#endif

#endif // SOLAR_PUMP_H
