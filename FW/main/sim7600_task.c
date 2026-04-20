/**
 * @file sim7600_task.c
 * @brief SIM7600 Modem Management Task
 * @author Ye Min Htwe
 * @date 17 January 2026
 */

#include "app_main.h"

static const char *TAG_SIM = "sim7600_task";

//**************************************************************************************
//Name          : sim7600_task
//Description   : FreeRTOS task for SIM7600 modem initialization and management
//Input         : void *pvParameters
//Output        : None
//Return        : None
//**************************************************************************************
void sim7600_task(void *pvParameters)
{
    ESP_LOGI(TAG_SIM, "=== SIM7600 Task Started ===\n");
    
    //===================================================================================
    // STEP 1: Configure and Initialize SIM7600 Driver
    //===================================================================================
    ESP_LOGI(TAG_SIM, "Step 1: Configuring SIM7600 driver...");
    sim7600_config_t sim_config = {
        .uart_num = UART_NUM_0,
        .tx_pin = GSM_UART_TX,
        .rx_pin = GSM_UART_RX,
        .power_key_pin = GSM_POWER_KEY,
        .status_pin = GSM_STATUS_PIN,
        .flight_mode_pin = GSM_FLIGHT_MODE,
        .baud_rate = 115200,
        .rx_buffer_size = 1024,
        .tx_buffer_size = 1024,
    };
    
    esp_err_t ret = sim7600_init(&sim_config);
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG_SIM, "Driver initialization FAILED!");
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG_SIM, "Driver initialized\n");
    
    //===================================================================================
    // STEP 2: Power On the Module
    //===================================================================================
    ESP_LOGI(TAG_SIM, "Step 2: Powering on SIM7600 module...");
    ret = sim7600_power_on();
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG_SIM, "Power on FAILED!");
        vTaskDelete(NULL);
        return;
    }
    ESP_LOGI(TAG_SIM, "Module powered on\n");
    
    //===================================================================================
    // STEP 3: Establish AT Communication (with auto-reset on failure)
    //===================================================================================
    ESP_LOGI(TAG_SIM, "Step 3: Establishing AT communication...");
    
    #define MAX_AT_ATTEMPTS 10      // Try 10 AT commands before reset
    #define AT_RETRY_DELAY_MS 2000  // Wait 2 seconds between attempts
    
    int reset_count = 0;
    bool communication_ok = false;
    
    while (!communication_ok) 
    {
        // Try sending AT command multiple times
        for (int attempt = 1; attempt <= MAX_AT_ATTEMPTS; attempt++) 
        {
            ESP_LOGI(TAG_SIM, "  Attempt %d/%d: Sending AT...", attempt, MAX_AT_ATTEMPTS);
            
            ret = sim7600_check_ready();
            if (ret == ESP_OK) 
            {
                ESP_LOGI(TAG_SIM, "Modem responding to AT commands!");
                g_modem_ready = true;
                communication_ok = true;
                break;  // Exit attempt loop
            }
            
            ESP_LOGW(TAG_SIM, "  No response, waiting %d seconds...", AT_RETRY_DELAY_MS/1000);
            vTaskDelay(pdMS_TO_TICKS(AT_RETRY_DELAY_MS));
        }
        
        // If still no response after all attempts, check status and reset if needed
        if (!communication_ok) 
        {
            reset_count++;
            ESP_LOGW(TAG_SIM, "All %d attempts failed! (Reset #%d)", 
                     MAX_AT_ATTEMPTS, reset_count);
            
            // Check if module is still powered on by reading status pin
            int status_level = gpio_get_level(GSM_STATUS_PIN);
            ESP_LOGI(TAG_SIM, "  STATUS pin level: %d (1=ON, 0=OFF)", status_level);
            
            if (status_level == 0) 
            {
                ESP_LOGW(TAG_SIM, "  Module powered off! STATUS pin is LOW");
            } 
            else 
            {
                ESP_LOGI(TAG_SIM, "  Module powered on but not responding (STATUS pin is HIGH)");
            }
            
            g_modem_ready = false;
            vTaskDelay(pdMS_TO_TICKS(1000));
            
            // Reset the module (will power on if off, skip if already on based on STATUS pin)
            ESP_LOGI(TAG_SIM, "  Resetting modem...");
            ret = sim7600_reset();
            if (ret != ESP_OK) 
            {
                ESP_LOGE(TAG_SIM, "Reset failed! Waiting before retry...");
                vTaskDelay(pdMS_TO_TICKS(2000));
            }
        }
    }
    ESP_LOGI(TAG_SIM, "AT communication established\n");
    
    //===================================================================================
    // STEP 4: Configure Basic Modem Settings
    //===================================================================================
    ESP_LOGI(TAG_SIM, "Step 4: Configuring modem settings...");
    
    char response[64];
    
    // Disable command echo (so modem doesn't echo back commands)
    ESP_LOGI(TAG_SIM, "  Disabling echo...");
    ret = sim7600_send_at_cmd("ATE0", response, sizeof(response), 1000);
    if (ret == ESP_OK) 
    {
        ESP_LOGI(TAG_SIM, "  Echo disabled");
    } 
    else 
    {
        ESP_LOGW(TAG_SIM, "  Echo disable failed (continuing anyway)");
    }
    
    //********************
    // Configure APN
    //********************
    sim7600_apn_config_t apn_config = {
        .apn = CONFIG_GSM_APN,
        .user = CONFIG_GSM_USER,
        .pass = CONFIG_GSM_PASS,
    };
    
    ESP_LOGI(TAG_SIM, "Configuring APN: %s", apn_config.apn);
    ret = sim7600_configure_apn(&apn_config);
    if (ret != ESP_OK) 
    {
        ESP_LOGW(TAG_SIM, "APN configuration failed, continuing anyway");
    }

    //**********************************
    // Wait for network registration
    //**********************************
    ESP_LOGI(TAG_SIM, "Waiting for network registration...");
    ret = sim7600_wait_network_registration(60000);
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG_SIM, "Network registration failed");
        vTaskDelete(NULL);
        return;
    }
    
    // Get signal quality
    int rssi;
    sim7600_get_signal_quality(&rssi);
    
    // Open network connection
    ret = sim7600_network_open();

    
    // Wait for network to establish and verify status
    ESP_LOGI(TAG_SIM, "Waiting for network to establish...");
    vTaskDelay(pdMS_TO_TICKS(3000));  // Wait 3 seconds
    
    // Verify network is open
    ret = sim7600_send_at_cmd("AT+NETOPEN?", response, sizeof(response), 5000);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG_SIM, "Network status: %s", response);
    }

    
    // Test connectivity with ping
    ESP_LOGI(TAG_SIM, "Testing connectivity...");
    ret = sim7600_ping("8.8.8.8");
    if (ret != ESP_OK) 
    {
        ESP_LOGW(TAG_SIM, "Ping test failed, but continuing...");
    }

    // Start MQTT service
    ESP_LOGI(TAG_SIM, "Starting MQTT service...");
    ret = sim7600_mqtt_start();
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG_SIM, "Failed to start MQTT service");
        vTaskDelete(NULL);
        return;
    }

    // Acquire MQTT client
    ESP_LOGI(TAG_SIM, "Acquiring MQTT client...");
    ret = sim7600_mqtt_acquire_client(CONFIG_TB_CLIENT_ID);
    if (ret != ESP_OK) 
    {
        ESP_LOGE(TAG_SIM, "Failed to acquire MQTT client");
        vTaskDelete(NULL);
        return;
    }
    
    // Connect to MQTT broker
    sim7600_mqtt_config_t mqtt_config = {
        .broker = CONFIG_TB_BROKER,
        .port = CONFIG_TB_PORT,
        .client_id = CONFIG_TB_CLIENT_ID,
        .username = CONFIG_TB_TOKEN,
        .password = "pump1",
        .keepalive = 60,
    };
    
    ESP_LOGI(TAG_SIM, "Connecting to MQTT broker: %s:%d", mqtt_config.broker, mqtt_config.port);
    ret = sim7600_mqtt_connect(&mqtt_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG_SIM, "Failed to connect to MQTT broker");
        vTaskDelete(NULL);
        return;
    }
    
    ESP_LOGI(TAG_SIM, "✓ SIM7600 initialization complete!");
    
    
    
    //===================================================================================
    // STEP 5: Task Main Loop (Keep Alive)
    //===================================================================================
    ESP_LOGI(TAG_SIM, "\n=== SIM7600 Task Running ===\n");
    
    while (1) 
    {
        // Task runs indefinitely, waiting for events
        // Future: Add periodic checks, MQTT processing, etc.
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    
}// end sim7600_task()
