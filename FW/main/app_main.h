/************************************************************************************  
File            :   app_main.h
Author          :   Ye Min Htwe
Date            :   17 January 2026
Organization    :   Myannovation
Description     :   Header for SGW01 SIM7600 Gateway Application
************************************************************************************/

#ifndef APP_MAIN_H
#define APP_MAIN_H


// Standard C libraries
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>

// ESP-IDF Libraries
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_system.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_log.h"
#include "driver/gpio.h"

// Component includes
#include "sim7600_driver.h"
#include "modbus_rtu.h"
#include "solar_pump.h"



// Constants and Macros
#define LONG_PRESS_TIME_MS 3000                                                         // Long press time (3 seconds)

// SIM7600 Pin Defines (ESP32-S3)
#define GSM_UART_TX         GPIO_NUM_43                                                 // SIM7600 UART TX
#define GSM_UART_RX         GPIO_NUM_44                                                 // SIM7600 UART RX
#define GSM_POWER_KEY       GPIO_NUM_39                                                 // SIM7600 power key
#define GSM_FLIGHT_MODE     GPIO_NUM_38                                                 // SIM7600 flight mode
#define GSM_STATUS_PIN      GPIO_NUM_36                                                 // SIM7600 status pin (input)
#define GSM_NET_STATUS      GPIO_NUM_37                                                 // SIM7600 network status (input)

// Modbus RS485 Pin Defines
#define MODBUS_UART_TX      GPIO_NUM_15                                                 // RS485 TX
#define MODBUS_UART_RX      GPIO_NUM_16                                                 // RS485 RX
#define MODBUS_RW_PIN       GPIO_NUM_4                                                  // RS485 Read/Write control

// Status LED
#define STATUS_LED          GPIO_NUM_11                                                 // Status LED

// Additional GPIO pins
#define GPIO_OUT_5          GPIO_NUM_5
#define GPIO_OUT_6          GPIO_NUM_6
#define GPIO_OUT_7          GPIO_NUM_7
#define GPIO_OUT_17         GPIO_NUM_17
#define GPIO_OUT_18         GPIO_NUM_18



static const char *TAG = "SGW01_SIM7600";                                               // Tag used for logging        

// Modbus write request structure
typedef struct {
    uint16_t reg_addr;
    uint16_t value;
} modbus_write_req_t;

// Event queue for inter-task communication
extern QueueHandle_t modbus_write_queue;

// Global modem ready flag
extern bool g_modem_ready;

// Function Declarations
void init_gpio(void);                                                                   // Initialize GPIO pins
void sim7600_task(void *pvParameters);                                                  // SIM7600 modem management task
void modbus_task(void *pvParameters);                                                   // Modbus communication task
void mqtt_task(void *pvParameters);                                                     // MQTT publish/subscribe task
void led_task(void *pvParameters);                                                      // LED status indication task




#endif // APP_MAIN_H
