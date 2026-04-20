/************************************************************************************  
File            :   task.c
Author          :   Ye Min Htwe
Date            :   2 November 2024
Organization    :   Myannovation
Description     :   Functions for Tasks
************************************************************************************/

//Includes
#include "app_main.h"
#include "task.h"

// TaskHandle_t blue_led_task_handle = NULL; // Define the variable
// TaskHandle_t green_led_task_handle = NULL; // Define the variable
// TaskHandle_t red_led_task_handle = NULL; // Define the variable


//**************************************************************************************
//Name          : stop_task
//Description   : Stops the task associated with the provided task handle.
//Input         : TaskHandle_t *task_handle - Pointer to the task handle to be stopped.
//                This handle should be non-NULL if a task is running.
//Output        : None
//Return        : None
//**************************************************************************************
void stop_task(TaskHandle_t *task_handle) 
{
    if (*task_handle != NULL)                                           // Check if the task handle is not NULL (task is running)
    {
        vTaskDelete(*task_handle);                                      // Delete the task associated with the handle
        *task_handle = NULL;                                            // Set the task handle to NULL to indicate it is no longer active
    }
}// end of stop_task()



//**************************************************************************************
//Name          : toggle_blue_led_task
//Description   : Task to toggle the blue LED on and off at a regular interval.
//Input         : void *pvParameters - Parameters for the task, typically unused.
//Output        : None
//Return        : None
//**************************************************************************************
void toggle_blue_led_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Starting Blue LED Toggle Task");                                         // Log message indicating task start

    while (1)                                                                               // Infinite loop to continuously toggle LED
    {
        gpio_set_level(BLUE_LED, 0);                                                        // Turn ON the LED (Active-low: 0 = ON)
        vTaskDelay(pdMS_TO_TICKS(500));                                                     // Wait for 500ms

        gpio_set_level(BLUE_LED, 1);                                                        // Turn OFF the LED
        vTaskDelay(pdMS_TO_TICKS(500));                                                     // Wait for 500ms
    }

}// end of toggle_blue_led_task()



//**************************************************************************************
//Name          : toggle_green_led_task
//Description   : Task to toggle the green LED on and off at a regular interval.
//Input         : void *pvParameters - Parameters for the task, typically unused.
//Output        : None
//Return        : None
//**************************************************************************************
void toggle_green_led_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Starting Green LED Toggle Task");                                        // Log message indicating task start

    while (1)                                                                               // Infinite loop to continuously toggle LED
    {
        gpio_set_level(GREEN_LED, 0);                                                       // Turn ON the LED (Active-low: 0 = ON)
        vTaskDelay(pdMS_TO_TICKS(500));                                                     // Wait for 500ms

        gpio_set_level(GREEN_LED, 1);                                                       // Turn OFF the LED
        vTaskDelay(pdMS_TO_TICKS(500));                                                     // Wait for 500ms
    }

}// end of toggle_green_led_task()



//**************************************************************************************
//Name          : toggle_red_led_task
//Description   : Task to toggle the red LED on and off at a regular interval.
//Input         : void *pvParameters - Parameters for the task, typically unused.
//Output        : None
//Return        : None
//**************************************************************************************
// Function to toggle Blue LED
void toggle_red_led_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Starting RED LED Toggle Task");                      // Log message indicating task start

    while (1)                                                           // Infinite loop to continuously toggle LED
    {
        gpio_set_level(RED_LED, 0);                                     // Turn ON the LED (Active-low: 0 = ON)
        vTaskDelay(pdMS_TO_TICKS(500));                                 // Wait for 500ms

        gpio_set_level(RED_LED, 1);                                     // Turn OFF the LED
        vTaskDelay(pdMS_TO_TICKS(500));                                 // Wait for 500ms
    }

}// end of toggle_red_led_task()



//**************************************************************************************
//Name          : toggle_all_led_task
//Description   : Task to toggle the red LED on and off at a regular interval.
//Input         : void *pvParameters - Parameters for the task, typically unused.
//Output        : None
//Return        : None
//**************************************************************************************
void toggle_all_led_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Starting togglling All LED task");

    while (1) 
    {
        // Turn LEDs ON
        gpio_set_level(BLUE_LED, 0);                // Active-low: 0 = ON
        gpio_set_level(GREEN_LED, 0);               // Active-low: 0 = ON
        gpio_set_level(RED_LED, 0);                 // Active-low: 0 = ON
        //gpio_set_level(BUZZER_PIN, 0);            // Active-low: 0 = ON
        vTaskDelay(pdMS_TO_TICKS(1000));            // Wait for 1 second

        // Turn LEDs OFF
        gpio_set_level(BLUE_LED, 1);                // Active-low: 1 = OFF
        gpio_set_level(GREEN_LED, 1);               // Active-low: 1 = OFF 
        gpio_set_level(RED_LED, 1);                 // Active-low: 1 = OFF
        //gpio_set_level(BUZZER_PIN, 1);            // Active-low: 1 = OFF
        vTaskDelay(pdMS_TO_TICKS(1000));            // Wait for 1 second
    }

}



//**************************************************************************************
//Name          : boot_button_task
//Description   : Task to reset Wi-Fi credentials on a long press of the BOOT button.
//Input         : void *pvParameters - Parameters for the task, typically unused.
//Output        : None
//Return        : None
//**************************************************************************************
void boot_button_task(void *arg) 
{
    ESP_LOGI(TAG, "Starting Boot Button Task");                                                 //

    int press_time = 0;                                                                         // Variable to keep track of how long the button is pressed
    while (1)                                                                                   // Infinite loop to continuously monitor the button state
    {
        if (gpio_get_level(BOOT_PIN) == 0)                                                      // Check if the BOOT button is pressed (active-low logic, 0 = pressed)
        {
            ESP_LOGI(TAG, "BOOT button pressed...");                                            // Log that the button is pressed
            press_time += 100;                                                                  // Increment press time counter by 100ms

            if (press_time >= LONG_PRESS_TIME_MS)                                               // If button held for LONG_PRESS_TIME_MS (3 seconds)
            {
                ESP_LOGI(TAG, "Long press detected! Resetting Wi-Fi provisioning...");          //
                esp_wifi_restore();                                                             // Clear Wi-Fi credentials stored in non-volatile storage
                esp_restart();                                                                  // Restart the system to re-enter Wi-Fi provisioning mode
            }
        } 
        else 
        {
            press_time = 0;                                                                     // Reset the press time counter if the button is released
        }
        vTaskDelay(pdMS_TO_TICKS(100));                                                         // Delay for 100ms before re-checking button state
    }
}// end of boot_button_task()





//**************************************************************************************
//Name          : ble_provisioning_task
//Description   : Task to handle BLE-based Wi-Fi provisioning, allowing the device
//                to connect to Wi-Fi using Bluetooth LE for initial configuration
//Input         : void *pvParameters - pointer to task parameters (not used here)
//Output        : None
//Return        : None
//**************************************************************************************
void ble_provisioning_task(void *pvParameters) 
{
    ESP_LOGI(TAG, "Starting BLE Provisioning Task");                                            // Log message indicating the task has started

    // Configure the provisioning scheme for Wi-Fi using Bluetooth LE
    wifi_prov_mgr_config_t config = {
        .scheme = wifi_prov_scheme_ble,                                                         // Set the scheme to use BLE transport with GATT Server.
        .scheme_event_handler = WIFI_PROV_EVENT_HANDLER_NONE,                                   // No scheme-specific event handler
    };

    // Initialize the provisioning manager with the specified config
    ESP_ERROR_CHECK(wifi_prov_mgr_init(config));                                                // Initialize the provisioning manager


    // Check if the device has already been provisioned 
    bool provisioned = false;                                                                   // Boolean to hold the provisioning status
    ESP_ERROR_CHECK(wifi_prov_mgr_is_provisioned(&provisioned));                                // Check the status

    if (!provisioned)                                                                           // If the device is not provisioned       
    {
        ESP_LOGI(TAG, "Starting BLE provisioning");                                             // Log the start of BLE provisioning


        // Start a task to toggle a blue LED during provisioning to indicate the status to the user
        xTaskCreate(toggle_blue_led_task, "toggle_blue_led_task", 2048, NULL, 5, NULL);         // Start the BLUE LED toggle task 


        // Configure Wi-Fi provisioning details
        wifi_prov_security_t security   = WIFI_PROV_SECURITY_1;                                 // Set security level to 1 (typically AES128)
        const char *service_name        = "PROV_MNVT_SMG-01";                                   // Unique service name for identification
        const char *pop                 = "12345678";                                           // Proof of Possession (PoP) for security
        const char *service_key         = NULL;                                                 // No service key needed


        // Start BLE provisioning with the defined security level, PoP, and service name
        ESP_ERROR_CHECK(wifi_prov_mgr_start_provisioning(security, pop, service_name, service_key));    //

        ESP_LOGI(TAG, "Use the ESP BLE Provisioning app to configure Wi-Fi.");                  // Provide app instructions to the user

    } 
    else                                                                                        // If the device is already provisioned
    {
        ESP_LOGI(TAG, "Device already provisioned, connecting to Wi-Fi....");                   // Log that device is already configured
    
        // Turn on the blue LED for 2 seconds to indicate the device is provisioned
        gpio_set_level(BLUE_LED, 1);                                                            // Turn on the blue LED
        vTaskDelay(pdMS_TO_TICKS(2000));                                                        // Delay for 2 seconds
        gpio_set_level(BLUE_LED, 0);                                                            // Turn off the blue LED after 2 seconds


        // Deinitialize the provisioning manager to free resources
        wifi_prov_mgr_deinit();                                                                 //   


        // Already provisioned, start Wi-Fi connection process
        ESP_ERROR_CHECK(esp_wifi_start());                                                      // Start the Wi-Fi connection 


        // Stop the blue LED task, if it is still running
        stop_task(&blue_led_task_handle);                                                       //

    }
    
    // Delete the task once provisioning or connection handling is done
    vTaskDelete(NULL);                                                                          //

}// end of ble_provisioning_task()










