/**
 * @file mqtt_task.c
 * @brief MQTT Publish/Subscribe Task
 * @author Ye Min Htwe
 * @date 17 January 2026
 */

#include "app_main.h"
#include "cJSON.h"

static const char *TAG_MQTT = "mqtt_task";

// External function to get pump data
extern solar_pump_data_t* modbus_get_pump_data(void);

// MQTT data callback
static void mqtt_data_callback(const char *topic, const uint8_t *payload, size_t length)
{
    ESP_LOGI(TAG_MQTT, "Received MQTT message on topic: %s", topic);
    ESP_LOGI(TAG_MQTT, "Payload: %.*s", length, payload);
    
    // Parse JSON payload
    char *payload_str = malloc(length + 1);
    if (payload_str) {
        memcpy(payload_str, payload, length);
        payload_str[length] = '\0';
        
        cJSON *json = cJSON_Parse(payload_str);
        if (json) {
            // Check for MControl parameter
            cJSON *mcontrol = cJSON_GetObjectItem(json, "MControl");
            if (mcontrol && cJSON_IsNumber(mcontrol)) {
                uint16_t control_value = (uint16_t)mcontrol->valueint;
                ESP_LOGI(TAG_MQTT, "Received MControl = %d", control_value);
                
                // Send write request to Modbus task
                modbus_write_req_t write_req = {
                    .reg_addr = PUMP_REG_CONTROL_ALARM,
                    .value = control_value
                };
                
                if (xQueueSend(modbus_write_queue, &write_req, pdMS_TO_TICKS(100)) != pdTRUE) {
                    ESP_LOGW(TAG_MQTT, "Failed to queue Modbus write request");
                }
            }
            
            cJSON_Delete(json);
        }
        
        free(payload_str);
    }
}

//**************************************************************************************
//Name          : mqtt_task
//Description   : FreeRTOS task for MQTT publish/subscribe operations
//Input         : void *pvParameters
//Output        : None
//Return        : None
//**************************************************************************************
void mqtt_task(void *pvParameters)
{
    ESP_LOGI(TAG_MQTT, "Starting MQTT task");
    
    // Wait for SIM7600 to be ready
    vTaskDelay(pdMS_TO_TICKS(30000));
    
    // Set MQTT data callback
    sim7600_set_mqtt_data_callback(mqtt_data_callback);
    
    // Subscribe to attributes topic
    ESP_LOGI(TAG_MQTT, "Subscribing to topic: %s", CONFIG_TB_SUB_TOPIC);
    esp_err_t ret = sim7600_mqtt_subscribe(CONFIG_TB_SUB_TOPIC, SIM7600_MQTT_QOS1);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG_MQTT, "Subscribed successfully");
    } else {
        ESP_LOGW(TAG_MQTT, "Subscription failed");
    }
    
    // Publishing state machine
    int publish_state = 0;
    TickType_t last_publish_time = xTaskGetTickCount();
    
    while (1) {
        // Check if it's time to publish
        TickType_t current_time = xTaskGetTickCount();
        if ((current_time - last_publish_time) >= pdMS_TO_TICKS(CONFIG_MQTT_PUBLISH_INTERVAL_MS)) {
            last_publish_time = current_time;
            
            // Get current pump data
            solar_pump_data_t *pump_data = modbus_get_pump_data();
            
            // Create JSON for current parameter
            char *json_str = NULL;
            uint16_t value = 0;
            
            switch (publish_state) {
                case 0:
                    value = pump_data->actual_voltage;
                    json_str = solar_pump_create_json_single(PUMP_REG_ACTUAL_VOLTAGE, value);
                    break;
                case 1:
                    value = pump_data->undervoltage_limit;
                    json_str = solar_pump_create_json_single(PUMP_REG_UNDERVOLTAGE_LIMIT, value);
                    break;
                case 2:
                    value = pump_data->overvoltage_limit;
                    json_str = solar_pump_create_json_single(PUMP_REG_OVERVOLTAGE_LIMIT, value);
                    break;
                case 3:
                    value = pump_data->actual_current;
                    json_str = solar_pump_create_json_single(PUMP_REG_ACTUAL_CURRENT, value);
                    break;
                case 4:
                    value = pump_data->overcurrent_limit;
                    json_str = solar_pump_create_json_single(PUMP_REG_OVERCURRENT_LIMIT, value);
                    break;
                case 5:
                    value = pump_data->input_power;
                    json_str = solar_pump_create_json_single(PUMP_REG_INPUT_POWER, value);
                    break;
                case 6:
                    value = pump_data->motor_speed;
                    json_str = solar_pump_create_json_single(PUMP_REG_MOTOR_SPEED, value);
                    break;
                case 7:
                    value = pump_data->actual_temperature;
                    json_str = solar_pump_create_json_single(PUMP_REG_ACTUAL_TEMPERATURE, value);
                    break;
                case 8:
                    value = pump_data->overheating_limit;
                    json_str = solar_pump_create_json_single(PUMP_REG_OVERHEATING_LIMIT, value);
                    break;
                case 9:
                    value = pump_data->working_speed;
                    json_str = solar_pump_create_json_single(PUMP_REG_WORKING_SPEED, value);
                    break;
                case 10:
                    value = pump_data->control_alarm;
                    json_str = solar_pump_create_json_single(PUMP_REG_CONTROL_ALARM, value);
                    break;
            }
            
            if (json_str) {
                ESP_LOGD(TAG_MQTT, "Publishing: %s", json_str);
                
                ret = sim7600_mqtt_publish(CONFIG_TB_PUB_TOPIC, 
                                          (const uint8_t*)json_str, 
                                          strlen(json_str), 
                                          SIM7600_MQTT_QOS0);
                
                if (ret == ESP_OK) {
                    ESP_LOGD(TAG_MQTT, "Published successfully (state %d)", publish_state);
                } else {
                    ESP_LOGW(TAG_MQTT, "Publish failed (state %d)", publish_state);
                }
                
                free(json_str);
            }
            
            // Move to next parameter
            publish_state++;
            if (publish_state > 10) {
                publish_state = 0;
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
