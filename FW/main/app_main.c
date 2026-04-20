/************************************************************************************  
File            :   app_main.c
Author          :   Ye Min Htwe
Date            :   17 January 2026
Organization    :   Myannovation
Description     :   SGW01 SIM7600 Gateway Main Application
************************************************************************************/

#include "app_main.h"

// Global queue for Modbus write requests
// QueueHandle_t modbus_write_queue = NULL;

// Global flag: true when modem responds to AT commands
bool g_modem_ready = false;


//**************************************************************************************
//Name          : init_gpio
//Description   : Initializes the GPIOs used in the application
//Input         : None
//Output        : None
//Return        : None
//**************************************************************************************
void init_gpio(void) 
{
    ESP_LOGI(TAG, ">> GPIO Peripherals Setting Up...");

    // Configure status LED
    gpio_reset_pin(STATUS_LED);
    gpio_set_direction(STATUS_LED, GPIO_MODE_OUTPUT);
    gpio_set_level(STATUS_LED, 1); // LED off initially

    // Configure GSM power key
    gpio_reset_pin(GSM_POWER_KEY);
    gpio_set_direction(GSM_POWER_KEY, GPIO_MODE_OUTPUT);
    gpio_set_level(GSM_POWER_KEY, 0);  // 

    // Configure additional output pins
    gpio_reset_pin(GPIO_OUT_5);
    gpio_set_direction(GPIO_OUT_5, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(GPIO_OUT_6);
    gpio_set_direction(GPIO_OUT_6, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(GPIO_OUT_7);
    gpio_set_direction(GPIO_OUT_7, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(GPIO_OUT_17);
    gpio_set_direction(GPIO_OUT_17, GPIO_MODE_OUTPUT);
    
    gpio_reset_pin(GPIO_OUT_18);
    gpio_set_direction(GPIO_OUT_18, GPIO_MODE_OUTPUT);

    ESP_LOGI(TAG, ">> GPIO Peripherals Setting Up Finished\n");
}


//**************************************************************************************
//Name          : led_task
//Description   : LED blinks at different speeds:
//                - Slow (1000ms) when modem powered on but not yet ready
//                - Fast (250ms) when modem responding to AT commands
//Input         : void *pvParameters
//Output        : None
//Return        : None
//**************************************************************************************
void led_task(void *pvParameters)
{
    ESP_LOGI(TAG, "Starting LED task");
    
    bool led_state = false;
    uint32_t blink_delay_ms = 1000;  // Default slow blink
    
    while (1) {
        // Check if SIM7600 is powered on (STATUS pin HIGH)
        if (gpio_get_level(GSM_STATUS_PIN) == 1) {
            // Determine blink speed based on modem ready state
            if (g_modem_ready) {
                blink_delay_ms = 250;  // Fast blink when modem ready
            } else {
                blink_delay_ms = 1000;  // Slow blink when powered but not ready
            }
            
            // Blink LED
            led_state = !led_state;
            gpio_set_level(STATUS_LED, led_state);
        } else {
            // Modem is off - keep LED off
            gpio_set_level(STATUS_LED, 0);  // LED off (active high)
            led_state = false;
            blink_delay_ms = 1000;
        }
        
        vTaskDelay(pdMS_TO_TICKS(blink_delay_ms));
    }
}


//**************************************************************************************
//Name          : app_main
//Description   : Main application entry point
//Input         : None
//Output        : None
//Return        : None
//**************************************************************************************
void app_main(void)
{
    // Log startup information
    ESP_LOGI(TAG, "********************************* SYSTEM INFO *********************************");
    ESP_LOGI(TAG, ">> Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, ">> IDF version: %s", esp_get_idf_version());
    ESP_LOGI(TAG, ">> Project: SGW01 SIM7600 Solar Pump Gateway");

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // Initialize GPIO
    init_gpio();

    // Create event queue for Modbus write requests
    // modbus_write_queue = xQueueCreate(10, sizeof(modbus_write_req_t));
    // if (modbus_write_queue == NULL) {
    //     ESP_LOGE(TAG, "Failed to create Modbus write queue");
    //     return;
    // }

    // Create FreeRTOS tasks
    xTaskCreate(led_task, "led_task", 2048, NULL, 5, NULL);
    xTaskCreate(sim7600_task, "sim7600_task", 8192, NULL, 6, NULL);
    // xTaskCreate(modbus_task, "modbus_task", 4096, NULL, 7, NULL);
    // xTaskCreate(mqtt_task, "mqtt_task", 6144, NULL, 6, NULL);

    ESP_LOGI(TAG, "All tasks created successfully");
    ESP_LOGI(TAG, "System initialization complete");
}
