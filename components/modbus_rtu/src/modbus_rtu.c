/**
 * @file modbus_rtu.c
 * @brief Modbus RTU Master Implementation
 */

#include "modbus_rtu.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>

static const char *TAG = "modbus_rtu";

// Module state
static struct {
    uart_port_t uart_num;
    int rw_pin;
    bool initialized;
    SemaphoreHandle_t mutex;
} modbus_state = {0};

esp_err_t modbus_init(const modbus_config_t *config)
{
    if (!config) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Initializing Modbus RTU master");
    
    // Configure UART
    uart_config_t uart_config = {
        .baud_rate = config->baud_rate,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    ESP_ERROR_CHECK(uart_driver_install(config->uart_num, config->rx_buffer_size,
                                        config->tx_buffer_size, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(config->uart_num, &uart_config));
    ESP_ERROR_CHECK(uart_set_pin(config->uart_num, config->tx_pin, config->rx_pin,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    
    // Configure RW pin for RS485 direction control
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << config->rw_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(config->rw_pin, 0); // Default to receive mode
    
    // Initialize state
    modbus_state.uart_num = config->uart_num;
    modbus_state.rw_pin = config->rw_pin;
    modbus_state.mutex = xSemaphoreCreateMutex();
    modbus_state.initialized = true;
    
    ESP_LOGI(TAG, "Modbus RTU initialized (UART%d, %d baud)", config->uart_num, config->baud_rate);
    return ESP_OK;
}

uint16_t modbus_calculate_crc(const uint8_t *data, uint8_t length)
{
    uint16_t crc = 0xFFFF;
    
    for (uint8_t i = 0; i < length; i++) {
        crc ^= data[i];
        
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    
    return crc;
}

esp_err_t modbus_read_holding_registers(uint8_t slave_addr, uint16_t start_addr,
                                        uint16_t num_regs, uint16_t *buffer)
{
    if (!modbus_state.initialized || !buffer || num_regs == 0 || num_regs > MODBUS_MAX_REGISTERS) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // Take mutex
    if (xSemaphoreTake(modbus_state.mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    
    uint8_t tx_frame[8];
    uint8_t rx_frame[256];
    
    // Build request frame
    tx_frame[0] = slave_addr;
    tx_frame[1] = MODBUS_FC_READ_HOLDING_REGISTERS;
    tx_frame[2] = (start_addr >> 8) & 0xFF;
    tx_frame[3] = start_addr & 0xFF;
    tx_frame[4] = (num_regs >> 8) & 0xFF;
    tx_frame[5] = num_regs & 0xFF;
    
    // Calculate CRC
    uint16_t crc = modbus_calculate_crc(tx_frame, 6);
    tx_frame[6] = crc & 0xFF;
    tx_frame[7] = (crc >> 8) & 0xFF;
    
    // Flush UART
    uart_flush(modbus_state.uart_num);
    
    // Set to transmit mode
    gpio_set_level(modbus_state.rw_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Send request
    uart_write_bytes(modbus_state.uart_num, (const char*)tx_frame, 8);
    uart_wait_tx_done(modbus_state.uart_num, pdMS_TO_TICKS(100));
    
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Set to receive mode
    gpio_set_level(modbus_state.rw_pin, 0);
    
    // Calculate expected response length
    // slave_addr(1) + func_code(1) + byte_count(1) + data(num_regs*2) + crc(2)
    int expected_len = 5 + (num_regs * 2);
    
    // Wait for response
    int64_t start_time = esp_timer_get_time() / 1000;
    int rx_len = 0;
    
    while (rx_len < expected_len) {
        int len = uart_read_bytes(modbus_state.uart_num, rx_frame + rx_len,
                                  expected_len - rx_len, pdMS_TO_TICKS(100));
        if (len > 0) {
            rx_len += len;
        }
        
        // Check timeout
        int64_t elapsed = (esp_timer_get_time() / 1000) - start_time;
        if (elapsed > MODBUS_TIMEOUT_MS) {
            xSemaphoreGive(modbus_state.mutex);
            ESP_LOGW(TAG, "Modbus read timeout");
            return ESP_ERR_TIMEOUT;
        }
    }
    
    // Validate response
    if (rx_len < expected_len) {
        xSemaphoreGive(modbus_state.mutex);
        ESP_LOGW(TAG, "Incomplete response (got %d, expected %d)", rx_len, expected_len);
        return ESP_FAIL;
    }
    
    // Check slave address and function code
    if (rx_frame[0] != slave_addr || rx_frame[1] != MODBUS_FC_READ_HOLDING_REGISTERS) {
        xSemaphoreGive(modbus_state.mutex);
        ESP_LOGW(TAG, "Invalid response header");
        return ESP_FAIL;
    }
    
    // Validate CRC
    uint16_t received_crc = rx_frame[rx_len - 2] | (rx_frame[rx_len - 1] << 8);
    uint16_t calculated_crc = modbus_calculate_crc(rx_frame, rx_len - 2);
    
    if (received_crc != calculated_crc) {
        xSemaphoreGive(modbus_state.mutex);
        ESP_LOGW(TAG, "CRC mismatch (received: 0x%04X, calculated: 0x%04X)", 
                 received_crc, calculated_crc);
        return ESP_FAIL;
    }
    
    // Extract register values
    for (int i = 0; i < num_regs; i++) {
        buffer[i] = (rx_frame[3 + i*2] << 8) | rx_frame[4 + i*2];
    }
    
    xSemaphoreGive(modbus_state.mutex);
    
    ESP_LOGD(TAG, "Read %d registers from slave 0x%02X starting at 0x%04X", 
             num_regs, slave_addr, start_addr);
    
    return ESP_OK;
}

esp_err_t modbus_write_single_register(uint8_t slave_addr, uint16_t reg_addr, uint16_t value)
{
    if (!modbus_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    // Take mutex
    if (xSemaphoreTake(modbus_state.mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    
    uint8_t tx_frame[8];
    uint8_t rx_frame[8];
    
    // Build request frame
    tx_frame[0] = slave_addr;
    tx_frame[1] = MODBUS_FC_WRITE_SINGLE_REGISTER;
    tx_frame[2] = (reg_addr >> 8) & 0xFF;
    tx_frame[3] = reg_addr & 0xFF;
    tx_frame[4] = (value >> 8) & 0xFF;
    tx_frame[5] = value & 0xFF;
    
    // Calculate CRC
    uint16_t crc = modbus_calculate_crc(tx_frame, 6);
    tx_frame[6] = crc & 0xFF;
    tx_frame[7] = (crc >> 8) & 0xFF;
    
    // Flush UART
    uart_flush(modbus_state.uart_num);
    
    // Set to transmit mode
    gpio_set_level(modbus_state.rw_pin, 1);
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Send request
    uart_write_bytes(modbus_state.uart_num, (const char*)tx_frame, 8);
    uart_wait_tx_done(modbus_state.uart_num, pdMS_TO_TICKS(100));
    
    vTaskDelay(pdMS_TO_TICKS(1));
    
    // Set to receive mode
    gpio_set_level(modbus_state.rw_pin, 0);
    
    // Wait for response (echo of request)
    int64_t start_time = esp_timer_get_time() / 1000;
    int rx_len = 0;
    
    while (rx_len < 8) {
        int len = uart_read_bytes(modbus_state.uart_num, rx_frame + rx_len,
                                  8 - rx_len, pdMS_TO_TICKS(100));
        if (len > 0) {
            rx_len += len;
        }
        
        // Check timeout
        int64_t elapsed = (esp_timer_get_time() / 1000) - start_time;
        if (elapsed > MODBUS_TIMEOUT_MS) {
            xSemaphoreGive(modbus_state.mutex);
            ESP_LOGW(TAG, "Modbus write timeout");
            return ESP_ERR_TIMEOUT;
        }
    }
    
    // Validate response (should echo request)
    if (memcmp(tx_frame, rx_frame, 8) != 0) {
        xSemaphoreGive(modbus_state.mutex);
        ESP_LOGW(TAG, "Write response mismatch");
        return ESP_FAIL;
    }
    
    xSemaphoreGive(modbus_state.mutex);
    
    ESP_LOGD(TAG, "Wrote register 0x%04X = 0x%04X to slave 0x%02X", 
             reg_addr, value, slave_addr);
    
    return ESP_OK;
}
