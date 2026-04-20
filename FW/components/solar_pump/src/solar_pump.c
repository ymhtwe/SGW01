/**
 * @file solar_pump.c
 * @brief Solar Pump Data Management Implementation
 */

#include "solar_pump.h"
#include "modbus_rtu.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "solar_pump";

// Parameter name mapping
static const char* param_names[PUMP_REG_COUNT] = {
    "Actual_voltage",
    "Undervoltage_limit",
    "Overvoltage_limit",
    "Actual_current",
    "Overcurrent_limit",
    "Input_power",
    "Motor_speed",
    "Actual_temperature",
    "Overheating_limit",
    "Working_speed",
    "Control/alarm",
    "Device_address"
};

esp_err_t solar_pump_read_all(uint8_t slave_addr, solar_pump_data_t *data)
{
    if (!data) {
        return ESP_ERR_INVALID_ARG;
    }
    
    uint16_t registers[PUMP_REG_COUNT];
    
    // Read all 12 registers starting from address 0
    esp_err_t ret = modbus_read_holding_registers(slave_addr, 0, PUMP_REG_COUNT, registers);
    
    if (ret == ESP_OK) {
        // Copy to data structure
        data->actual_voltage = registers[PUMP_REG_ACTUAL_VOLTAGE];
        data->undervoltage_limit = registers[PUMP_REG_UNDERVOLTAGE_LIMIT];
        data->overvoltage_limit = registers[PUMP_REG_OVERVOLTAGE_LIMIT];
        data->actual_current = registers[PUMP_REG_ACTUAL_CURRENT];
        data->overcurrent_limit = registers[PUMP_REG_OVERCURRENT_LIMIT];
        data->input_power = registers[PUMP_REG_INPUT_POWER];
        data->motor_speed = registers[PUMP_REG_MOTOR_SPEED];
        data->actual_temperature = registers[PUMP_REG_ACTUAL_TEMPERATURE];
        data->overheating_limit = registers[PUMP_REG_OVERHEATING_LIMIT];
        data->working_speed = registers[PUMP_REG_WORKING_SPEED];
        data->control_alarm = registers[PUMP_REG_CONTROL_ALARM];
        data->device_address = registers[PUMP_REG_DEVICE_ADDRESS];
        
        ESP_LOGD(TAG, "Read pump data: V=%d, I=%d, P=%d, T=%d, Speed=%d",
                 data->actual_voltage, data->actual_current, data->input_power,
                 data->actual_temperature, data->motor_speed);
    } else {
        ESP_LOGW(TAG, "Failed to read pump data");
    }
    
    return ret;
}

esp_err_t solar_pump_write_control(uint8_t slave_addr, uint16_t control_value)
{
    ESP_LOGI(TAG, "Writing control register: 0x%04X", control_value);
    
    // Write to register 10 (Control/alarm)
    return modbus_write_single_register(slave_addr, PUMP_REG_CONTROL_ALARM, control_value);
}

const char* solar_pump_get_param_name(pump_register_t reg)
{
    if (reg >= PUMP_REG_COUNT) {
        return "Unknown";
    }
    
    return param_names[reg];
}

char* solar_pump_create_json_single(pump_register_t reg, uint16_t value)
{
    if (reg >= PUMP_REG_COUNT) {
        return NULL;
    }
    
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return NULL;
    }
    
    cJSON_AddNumberToObject(root, param_names[reg], value);
    
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    return json_str;
}

char* solar_pump_create_json_all(const solar_pump_data_t *data)
{
    if (!data) {
        return NULL;
    }
    
    cJSON *root = cJSON_CreateObject();
    if (!root) {
        return NULL;
    }
    
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_ACTUAL_VOLTAGE], data->actual_voltage);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_UNDERVOLTAGE_LIMIT], data->undervoltage_limit);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_OVERVOLTAGE_LIMIT], data->overvoltage_limit);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_ACTUAL_CURRENT], data->actual_current);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_OVERCURRENT_LIMIT], data->overcurrent_limit);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_INPUT_POWER], data->input_power);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_MOTOR_SPEED], data->motor_speed);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_ACTUAL_TEMPERATURE], data->actual_temperature);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_OVERHEATING_LIMIT], data->overheating_limit);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_WORKING_SPEED], data->working_speed);
    cJSON_AddNumberToObject(root, param_names[PUMP_REG_CONTROL_ALARM], data->control_alarm);
    
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    return json_str;
}
