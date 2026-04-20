/************************************************************************************  
File            :   task.h
Author          :   Ye Min Htwe
Date            :   2 November 2024
Organization    :   Myannovation
Description     :   Header for tasks
************************************************************************************/


#ifndef TASK_H
#define TASK_H

extern TaskHandle_t blue_led_task_handle;

// Task Handles
// extern TaskHandle_t blue_led_task_handle       = NULL;                                                                     // task handle for the blue LED toggle task
// extern TaskHandle_t green_led_task_handle      = NULL;                                                                     // task handle for the green LED toggle task
// extern TaskHandle_t red_led_task_handle        = NULL;                                                                     // task handle for the red LED toggle task


// Function Prototypes
void stop_task(TaskHandle_t *task_handle);                                              // Stops the task associated with the provided task handle.

void toggle_blue_led_task(void *pvParameters);                                          // Task to toggle the blue LED on and off at a regular interval.
void toggle_green_led_task(void *pvParameters);                                         // Task to toggle the green LED on and off at a regular interval.
void toggle_red_led_task(void *pvParameters);                                           // Task to toggle the red LED on and off at a regular interval.
void toggle_all_led_task(void *pvParameters);                                           // Task to toggle all LED on and off at a regular interval.

void boot_button_task(void *arg);                                                       // Task to reset Wi-Fi credentials on a long press of the BOOT button.
void ble_provisioning_task(void *pvParameters);                                         //





// static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);
void mqtt_publish_task(void *pvParameters);                                             //



// static void log_error_if_nonzero(const char *message, int error_code);

void mqtt_publish_light_intensity_task(void *pvParameters); 








#endif // TASK_H
