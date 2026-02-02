/**
 * @file sim7600_at.c
 * @brief SIM7600 AT Command Interface Implementation
 */

#include "sim7600_driver.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <string.h>
#include <stdio.h>

static const char *TAG = "sim7600_at";

// Module state
static struct {
    uart_port_t uart_num;
    int power_key_pin;
    int status_pin;
    int flight_mode_pin;
    bool initialized;
    SemaphoreHandle_t uart_mutex;
    sim7600_mqtt_data_cb_t mqtt_data_cb;
    sim7600_network_cb_t network_cb;
} sim7600_state = {0};

// Helper function to read line from UART
static esp_err_t read_line(char *buffer, size_t buf_size, uint32_t timeout_ms)
{
    size_t pos = 0;
    int64_t start_time = esp_timer_get_time() / 1000;
    
    while (pos < buf_size - 1) {
        uint8_t ch;
        int len = uart_read_bytes(sim7600_state.uart_num, &ch, 1, pdMS_TO_TICKS(100));
        
        if (len > 0) {
            if (ch == '\n') {
                buffer[pos] = '\0';
                // Remove trailing \r if present
                if (pos > 0 && buffer[pos-1] == '\r') {
                    buffer[pos-1] = '\0';
                }
                return ESP_OK;
            } else if (ch != '\r') {
                buffer[pos++] = ch;
            }
        }
        
        // Check timeout
        int64_t elapsed = (esp_timer_get_time() / 1000) - start_time;
        if (elapsed > timeout_ms) {
            buffer[pos] = '\0';
            return ESP_ERR_TIMEOUT;
        }
    }
    
    buffer[buf_size - 1] = '\0';
    return ESP_ERR_NO_MEM;
}

esp_err_t sim7600_init(const sim7600_config_t *config)
{
    if (!config) 
    {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Initializing SIM7600 driver");
    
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
    
    // Configure GPIO pins
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << config->power_key_pin) | (1ULL << config->flight_mode_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    // Configure status pin as input
    io_conf.pin_bit_mask = (1ULL << config->status_pin);
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);
    
    // Initialize state
    sim7600_state.uart_num = config->uart_num;
    sim7600_state.power_key_pin = config->power_key_pin;
    sim7600_state.status_pin = config->status_pin;
    sim7600_state.flight_mode_pin = config->flight_mode_pin;
    sim7600_state.uart_mutex = xSemaphoreCreateMutex();
    sim7600_state.initialized = true;
    
    // Set flight mode low (normal operation)
    gpio_set_level(config->flight_mode_pin, 0);
    
    ESP_LOGI(TAG, "SIM7600 driver initialized");
    return ESP_OK;

}//  end of sim7600_init()




esp_err_t sim7600_power_on(void)
{
    if (!sim7600_state.initialized) 
    {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "Powering on SIM7600...");
   
    // Ensure PWRKEY starts HIGH (inactive) - PNP: GPIO HIGH = transistor OFF = PWRKEY HIGH
    gpio_set_level(sim7600_state.power_key_pin, 1);     // GPIO=HIGH → Transistor OFF → PWRKEY HIGH (inactive)
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // Pull PWRKEY LOW for 1.1 seconds to power on - PNP: GPIO LOW = transistor ON = PWRKEY LOW
    gpio_set_level(sim7600_state.power_key_pin, 0);     // GPIO=LOW → Transistor ON → PWRKEY LOW (active)
    vTaskDelay(pdMS_TO_TICKS(1100));                    // Hold LOW for 1.1s (per datasheet: 500-1100ms)
    
    // Release PWRKEY back to HIGH (inactive)
    gpio_set_level(sim7600_state.power_key_pin, 1);     // GPIO=HIGH → Transistor OFF → PWRKEY HIGH (inactive)
    
    // Wait for module to boot
    ESP_LOGI(TAG, "Waiting for module to boot...");
    vTaskDelay(pdMS_TO_TICKS(15000));                   // Wait 15 seconds for boot
    
    // Check status pin
    if (gpio_get_level(sim7600_state.status_pin) == 1) 
    {
        ESP_LOGI(TAG, "SIM7600 powered on successfully\n");
        return ESP_OK;
    } 
    else 
    {
        ESP_LOGW(TAG, "SIM7600 status pin not high\n");
        return ESP_ERR_TIMEOUT;
    }

}// end sim7600_power_on()




esp_err_t sim7600_power_off(void)
{
    if (!sim7600_state.initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "Powering off SIM7600...");
    
    // Send AT+CPOF command
    char response[64];
    esp_err_t ret = sim7600_send_at_cmd("AT+CPOF", response, sizeof(response), 5000);
    
    vTaskDelay(pdMS_TO_TICKS(2000));
    return ret;
}

esp_err_t sim7600_reset(void)
{
    if (!sim7600_state.initialized) 
    {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "Resetting SIM7600 module...");
    
    // If module is already powered on, no need to reset
    if (gpio_get_level(sim7600_state.status_pin) == 1) 
    {
        ESP_LOGI(TAG, "Module is already on, skipping reset");
        return ESP_OK;
    }
    
    // Module is off, power it on
    ESP_LOGI(TAG, "Module is off, powering on...");
    return sim7600_power_on();
}

esp_err_t sim7600_send_at_cmd(const char *cmd, char *response, size_t response_size, uint32_t timeout_ms)
{
    if (!sim7600_state.initialized || !cmd) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // Take mutex
    if (xSemaphoreTake(sim7600_state.uart_mutex, pdMS_TO_TICKS(5000)) != pdTRUE) {
        return ESP_ERR_TIMEOUT;
    }
    
    // Flush UART
    uart_flush(sim7600_state.uart_num);
    
    // Send command
    char cmd_buf[256];
    snprintf(cmd_buf, sizeof(cmd_buf), "%s\r\n", cmd);
    uart_write_bytes(sim7600_state.uart_num, cmd_buf, strlen(cmd_buf));
    
    ESP_LOGI(TAG, "TX: %s", cmd);
    
    // Read response lines
    char line[SIM7600_RESPONSE_BUF_SIZE];
    bool got_ok = false;
    bool got_error = false;
    int64_t start_time = esp_timer_get_time() / 1000;
    
    if (response) {
        response[0] = '\0';
    }
    
    while (1) {
        esp_err_t ret = read_line(line, sizeof(line), 1000);
        
        if (ret == ESP_OK && strlen(line) > 0) {
            ESP_LOGI(TAG, "RX: %s", line);
            
            // Check for OK/ERROR
            if (strcmp(line, "OK") == 0) {
                got_ok = true;
                break;
            } else if (strstr(line, "ERROR") != NULL) {
                got_error = true;
                break;
            }
            
            // Store first non-empty response
            if (response && response[0] == '\0' && strlen(line) > 0) {
                strncpy(response, line, response_size - 1);
                response[response_size - 1] = '\0';
            }
        }
        
        // Check timeout
        int64_t elapsed = (esp_timer_get_time() / 1000) - start_time;
        if (elapsed > timeout_ms) {
            xSemaphoreGive(sim7600_state.uart_mutex);
            ESP_LOGW(TAG, "AT command timeout: %s", cmd);
            return ESP_ERR_TIMEOUT;
        }
    }
    
    xSemaphoreGive(sim7600_state.uart_mutex);
    
    if (got_error) {
        ESP_LOGW(TAG, "AT command error: %s", cmd);
        return ESP_FAIL;
    }
    
    return got_ok ? ESP_OK : ESP_FAIL;

}// end sim7600_send_at_cmd()

esp_err_t sim7600_check_ready(void)
{
    char response[64];
    return sim7600_send_at_cmd("ATI", response, sizeof(response), 1000);

}// end of sim7600_check_ready()

esp_err_t sim7600_configure_apn(const sim7600_apn_config_t *apn_config)
{
    if (!apn_config || !apn_config->apn) 
    {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Configuring APN: %s", apn_config->apn);
    
    char cmd[128];
    char response[64];
    
    // Set APN
    if (apn_config->user && apn_config->pass) 
    {
        snprintf(cmd, sizeof(cmd), "AT+CGDCONT=1,\"IP\",\"%s\",\"%s\",\"%s\"", 
                 apn_config->apn, apn_config->user, apn_config->pass);
    } 
    else 
    {
        snprintf(cmd, sizeof(cmd), "AT+CGDCONT=1,\"IP\",\"%s\"", apn_config->apn);
    }
    
    return sim7600_send_at_cmd(cmd, response, sizeof(response), 5000);

}// end of sim7600_configure_apn()

esp_err_t sim7600_wait_network_registration(uint32_t timeout_ms)
{   
    char response[64];
    int64_t start_time = esp_timer_get_time() / 1000;
    
    while (1) 
    {
        esp_err_t ret = sim7600_send_at_cmd("AT+CGREG?", response, sizeof(response), 5000);
        
        if (ret == ESP_OK) 
        {
            // Parse response: +CGREG: n,stat
            int n, stat;
            if (sscanf(response, "+CGREG: %d,%d", &n, &stat) == 2) 
            {
                if (stat == 1 || stat == 5) 
                {
                    ESP_LOGI(TAG, "Network registered (status: %d)", stat);
                    return ESP_OK;
                }
            }
        }
        
        // Check timeout
        int64_t elapsed = (esp_timer_get_time() / 1000) - start_time;
        if (elapsed > timeout_ms) 
        {
            ESP_LOGW(TAG, "Network registration timeout");
            return ESP_ERR_TIMEOUT;
        }
        
        vTaskDelay(pdMS_TO_TICKS(2000));
    }

}// end sim7600_wait_network_registration()

esp_err_t sim7600_get_signal_quality(int *rssi)
{
    ESP_LOGI(TAG, "Getting signal quality...");
    if (!rssi) 
    {
        return ESP_ERR_INVALID_ARG;
    }
    
    char response[64];
    esp_err_t ret = sim7600_send_at_cmd("AT+CSQ", response, sizeof(response), 5000);
    
    if (ret == ESP_OK) 
    {
        // Parse response: +CSQ: rssi,ber
        int rssi_val, ber;
        if (sscanf(response, "+CSQ: %d,%d", &rssi_val, &ber) == 2) 
        {
            *rssi = rssi_val;
            ESP_LOGI(TAG, "Signal quality: RSSI = %d, BER = %d", rssi_val, ber); 
            return ESP_OK;
        }
    }
    
    return ESP_FAIL;

}// end sim7600_get_signal_quality()

esp_err_t sim7600_network_open(void)
{
    ESP_LOGI(TAG, "Opening network connection...");
    
    char response[64];
    esp_err_t ret = sim7600_send_at_cmd("AT+NETOPEN", response, sizeof(response), 10000);
    
    if (ret == ESP_OK || strstr(response, "Network opened") != NULL) 
    {
        ESP_LOGI(TAG, "Network opened successfully");
        return ESP_OK;
    }
    
    return ret;

}// end sim7600_network_open()

esp_err_t sim7600_ping(const char *host)
{
    if (!host) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "Pinging %s...", host);
    
    char cmd[128];
    char response[128];
    
    // AT+CPING=host,retries,data_size,timeout,ttl
    snprintf(cmd, sizeof(cmd), "AT+CPING=\"%s\",4,32,1000,255", host);
    
    esp_err_t ret = sim7600_send_at_cmd(cmd, response, sizeof(response), 15000);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "Ping response: %s", response);
    } else {
        ESP_LOGW(TAG, "Ping failed");
    }
    
    return ret;
}

void sim7600_set_mqtt_data_callback(sim7600_mqtt_data_cb_t callback)
{
    sim7600_state.mqtt_data_cb = callback;
}

void sim7600_set_network_callback(sim7600_network_cb_t callback)
{
    sim7600_state.network_cb = callback;
}

esp_err_t sim7600_process(void)
{
    // Check for unsolicited messages
    char line[SIM7600_RESPONSE_BUF_SIZE];
    
    while (uart_read_bytes(sim7600_state.uart_num, (uint8_t*)line, 1, 0) > 0) {
        // Read rest of line
        if (read_line(line + 1, sizeof(line) - 1, 100) == ESP_OK) {
            ESP_LOGD(TAG, "URC: %s", line);
            
            // Handle MQTT messages
            if (strstr(line, "+CMQTTRX") != NULL) {
                // TODO: Parse MQTT message and call callback
                if (sim7600_state.mqtt_data_cb) {
                    // Parse topic and payload
                    // sim7600_state.mqtt_data_cb(topic, payload, length);
                }
            }
            
            // Handle network status changes
            if (strstr(line, "+CGREG") != NULL) {
                // TODO: Parse and call network callback
            }
        }
    }
    
    return ESP_OK;
}
