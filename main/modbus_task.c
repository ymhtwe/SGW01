/**
 * @file modbus_task.c
 * @brief Modbus RTU Communication Task
 * @author Ye Min Htwe
 * @date 17 January 2026
 */

#include "app_main.h"

static const char *TAG_MODBUS = "modbus_task";

// Global pump data
static solar_pump_data_t pump_data = {0};

//**************************************************************************************
//Name          : modbus_task
//Description   : FreeRTOS task for Modbus RTU communication
//Input         : void *pvParameters
//Output        : None
//Return        : None
//**************************************************************************************
void modbus_task(void *pvParameters)
{
    ESP_LOGI(TAG_MODBUS, "Starting Modbus task");
    
    // Configure Modbus
    modbus_config_t modbus_config = {
        .uart_num = UART_NUM_1,
        .tx_pin = MODBUS_UART_TX,
        .rx_pin = MODBUS_UART_RX,
        .rw_pin = MODBUS_RW_PIN,
        .baud_rate = CONFIG_MODBUS_BAUD_RATE,
        .rx_buffer_size = 256,
        .tx_buffer_size = 256,
    };
    
    // Initialize Modbus driver
    esp_err_t ret = modbus_init(&modbus_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG_MODBUS, "Failed to initialize Modbus driver");
        vTaskDelete(NULL);
        return;
    }
    
    ESP_LOGI(TAG_MODBUS, "Modbus initialized successfully");
    
    // Wait a bit for system to stabilize
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    modbus_write_req_t write_req;
    TickType_t last_read_time = xTaskGetTickCount();
    
    while (1) {
        // Check for write requests from MQTT
        if (xQueueReceive(modbus_write_queue, &write_req, 0) == pdTRUE) {
            ESP_LOGI(TAG_MODBUS, "Processing write request: reg=%d, value=%d", 
                     write_req.reg_addr, write_req.value);
            
            ret = solar_pump_write_control(CONFIG_MODBUS_SLAVE_ADDR, write_req.value);
            
            if (ret == ESP_OK) {
                ESP_LOGI(TAG_MODBUS, "Write successful");
            } else {
                ESP_LOGW(TAG_MODBUS, "Write failed");
            }
        }
        
        // Periodic read of all registers
        TickType_t current_time = xTaskGetTickCount();
        if ((current_time - last_read_time) >= pdMS_TO_TICKS(CONFIG_MODBUS_READ_INTERVAL_MS)) {
            last_read_time = current_time;
            
            ret = solar_pump_read_all(CONFIG_MODBUS_SLAVE_ADDR, &pump_data);
            
            if (ret == ESP_OK) {
                ESP_LOGD(TAG_MODBUS, "Read successful: V=%d, I=%d, P=%d, T=%d",
                         pump_data.actual_voltage, pump_data.actual_current,
                         pump_data.input_power, pump_data.actual_temperature);
            } else {
                ESP_LOGW(TAG_MODBUS, "Read failed");
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// Getter function for other tasks to access pump data
solar_pump_data_t* modbus_get_pump_data(void)
{
    return &pump_data;
}
