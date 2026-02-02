/**
 * @file sim7600_mqtt.c
 * @brief SIM7600 MQTT Client Implementation
 */

#include "sim7600_driver.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "sim7600_mqtt";

esp_err_t sim7600_mqtt_start(void)
{
    ESP_LOGI(TAG, "Starting MQTT service...");
    
    char response[64];
    return sim7600_send_at_cmd("AT+CMQTTSTART", response, sizeof(response), 10000);
}

esp_err_t sim7600_mqtt_stop(void)
{
    ESP_LOGI(TAG, "Stopping MQTT service...");
    
    char response[64];
    return sim7600_send_at_cmd("AT+CMQTTSTOP", response, sizeof(response), 10000);
}

esp_err_t sim7600_mqtt_acquire_client(const char *client_id)
{
    if (!client_id) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Acquiring MQTT client: %s", client_id);
    
    char cmd[128];
    char response[64];
    
    // Release any existing client first
    sim7600_send_at_cmd("AT+CMQTTREL=0", response, sizeof(response), 5000);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // Acquire new client (client_index=0, client_id, MQTT v3.1.1)
    snprintf(cmd, sizeof(cmd), "AT+CMQTTACCQ=0,\"%s\",0", client_id);
    
    return sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);
}

esp_err_t sim7600_mqtt_release_client(void)
{
    ESP_LOGI(TAG, "Releasing MQTT client");
    
    char response[64];
    return sim7600_send_at_cmd("AT+CMQTTREL=0", response, sizeof(response), 5000);
}

esp_err_t sim7600_mqtt_connect(const sim7600_mqtt_config_t *config)
{
    if (!config || !config->broker || !config->username) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Connecting to MQTT broker: %s:%d", config->broker, config->port);
    
    char cmd[256];
    char response[128];
    
    // Disconnect if already connected
    sim7600_send_at_cmd("AT+CMQTTDISC=0,60", response, sizeof(response), 5000);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // Connect: AT+CMQTTCONNECT=0,"tcp://broker:port",keepalive,clean_session,"username","password"
    if (config->password && strlen(config->password) > 0) {
        snprintf(cmd, sizeof(cmd), 
                 "AT+CMQTTCONNECT=0,\"tcp://%s:%d\",%d,0,\"%s\",\"%s\"",
                 config->broker, config->port, config->keepalive,
                 config->username, config->password);
    } else {
        snprintf(cmd, sizeof(cmd), 
                 "AT+CMQTTCONNECT=0,\"tcp://%s:%d\",%d,0,\"%s\"",
                 config->broker, config->port, config->keepalive,
                 config->username);
    }
    
    esp_err_t ret = sim7600_send_at_cmd(cmd, response, sizeof(response), SIM7600_MQTT_TIMEOUT_MS);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "MQTT connected successfully");
    } else {
        ESP_LOGW(TAG, "MQTT connection failed");
    }
    
    return ret;
}

esp_err_t sim7600_mqtt_disconnect(void)
{
    ESP_LOGI(TAG, "Disconnecting from MQTT broker");
    
    char response[64];
    return sim7600_send_at_cmd("AT+CMQTTDISC=0,60", response, sizeof(response), 5000);
}

esp_err_t sim7600_mqtt_subscribe(const char *topic, sim7600_mqtt_qos_t qos)
{
    if (!topic) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Subscribing to topic: %s (QoS %d)", topic, qos);
    
    char cmd[256];
    char response[64];
    
    // AT+CMQTTSUB=0,topic_length,qos
    snprintf(cmd, sizeof(cmd), "AT+CMQTTSUB=0,%d,%d", strlen(topic), qos);
    
    // Send command
    esp_err_t ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);
    
    if (ret == ESP_OK) {
        // Wait for '>' prompt and send topic
        vTaskDelay(pdMS_TO_TICKS(100));
        uart_write_bytes(SIM7600_UART_NUM, topic, strlen(topic));
        vTaskDelay(pdMS_TO_TICKS(500));
        
        ESP_LOGI(TAG, "Subscribed to topic successfully");
    }
    
    return ret;
}

esp_err_t sim7600_mqtt_unsubscribe(const char *topic)
{
    if (!topic) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Unsubscribing from topic: %s", topic);
    
    char cmd[256];
    char response[64];
    
    // AT+CMQTTUNSUB=0,topic_length
    snprintf(cmd, sizeof(cmd), "AT+CMQTTUNSUB=0,%d", strlen(topic));
    
    esp_err_t ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);
    
    if (ret == ESP_OK) {
        // Wait for '>' prompt and send topic
        vTaskDelay(pdMS_TO_TICKS(100));
        uart_write_bytes(SIM7600_UART_NUM, topic, strlen(topic));
        vTaskDelay(pdMS_TO_TICKS(500));
    }
    
    return ret;
}

esp_err_t sim7600_mqtt_publish(const char *topic, const uint8_t *payload, size_t length, sim7600_mqtt_qos_t qos)
{
    if (!topic || !payload) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGD(TAG, "Publishing to topic: %s (length: %d, QoS: %d)", topic, length, qos);
    
    char cmd[256];
    char response[64];
    
    // AT+CMQTTTOPIC=0,topic_length
    snprintf(cmd, sizeof(cmd), "AT+CMQTTTOPIC=0,%d", strlen(topic));
    esp_err_t ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);
    
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Wait for '>' prompt and send topic
    vTaskDelay(pdMS_TO_TICKS(100));
    uart_write_bytes(SIM7600_UART_NUM, topic, strlen(topic));
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // AT+CMQTTPAYLOAD=0,payload_length
    snprintf(cmd, sizeof(cmd), "AT+CMQTTPAYLOAD=0,%d", length);
    ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);
    
    if (ret != ESP_OK) {
        return ret;
    }
    
    // Wait for '>' prompt and send payload
    vTaskDelay(pdMS_TO_TICKS(100));
    uart_write_bytes(SIM7600_UART_NUM, (const char*)payload, length);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // AT+CMQTTPUB=0,qos,retain
    snprintf(cmd, sizeof(cmd), "AT+CMQTTPUB=0,%d,0", qos);
    ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 10000);
    
    if (ret == ESP_OK) {
        ESP_LOGD(TAG, "Message published successfully");
    } else {
        ESP_LOGW(TAG, "Message publish failed");
    }
    
    return ret;
}

esp_err_t sim7600_mqtt_is_connected(bool *connected)
{
    if (!connected) {
        return ESP_ERR_INVALID_ARG;
    }
    
    char response[64];
    esp_err_t ret = sim7600_send_at_cmd("AT+CMQTTCONNECT?", response, sizeof(response), 5000);
    
    if (ret == ESP_OK) {
        // Parse response to check connection status
        // +CMQTTCONNECT: 0,state
        int index, state;
        if (sscanf(response, "+CMQTTCONNECT: %d,%d", &index, &state) == 2) {
            *connected = (state == 3); // 3 = connected
            return ESP_OK;
        }
    }
    
    *connected = false;
    return ret;
}
