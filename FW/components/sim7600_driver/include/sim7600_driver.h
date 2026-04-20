/**
 * @file sim7600_driver.h
 * @brief SIM7600 4G/LTE Modem Driver for ESP-IDF
 * @author Ye Min Htwe
 * @date 17 January 2026
 * @organization Myannovation
 */

#ifndef SIM7600_DRIVER_H
#define SIM7600_DRIVER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/uart.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

// Configuration constants
#define SIM7600_UART_NUM            UART_NUM_0
#define SIM7600_UART_BAUD_RATE      115200
#define SIM7600_UART_BUF_SIZE       1024
#define SIM7600_AT_TIMEOUT_MS       5000
#define SIM7600_NETWORK_TIMEOUT_MS  60000
#define SIM7600_MQTT_TIMEOUT_MS     10000

// Response buffer size
#define SIM7600_RESPONSE_BUF_SIZE   512

// Network registration status
typedef enum {
    SIM7600_REG_NOT_REGISTERED = 0,
    SIM7600_REG_HOME_NETWORK = 1,
    SIM7600_REG_SEARCHING = 2,
    SIM7600_REG_DENIED = 3,
    SIM7600_REG_UNKNOWN = 4,
    SIM7600_REG_ROAMING = 5
} sim7600_reg_status_t;

// MQTT QoS levels
typedef enum {
    SIM7600_MQTT_QOS0 = 0,  // At most once
    SIM7600_MQTT_QOS1 = 1,  // At least once
    SIM7600_MQTT_QOS2 = 2   // Exactly once
} sim7600_mqtt_qos_t;

// Configuration structures
typedef struct {
    uart_port_t uart_num;
    int tx_pin;
    int rx_pin;
    int power_key_pin;
    int status_pin;
    int flight_mode_pin;
    uint32_t baud_rate;
    uint16_t rx_buffer_size;
    uint16_t tx_buffer_size;
} sim7600_config_t;

typedef struct {
    const char *apn;
    const char *user;
    const char *pass;
} sim7600_apn_config_t;

typedef struct {
    const char *broker;
    uint16_t port;
    const char *client_id;
    const char *username;
    const char *password;
    uint16_t keepalive;
} sim7600_mqtt_config_t;

// Callback function types
typedef void (*sim7600_mqtt_data_cb_t)(const char *topic, const uint8_t *payload, size_t length);
typedef void (*sim7600_network_cb_t)(bool registered, sim7600_reg_status_t status);

/**
 * @brief Initialize SIM7600 driver
 * @param config Driver configuration
 * @return ESP_OK on success
 */
esp_err_t sim7600_init(const sim7600_config_t *config);

/**
 * @brief Power on the SIM7600 module
 * @return ESP_OK on success
 */
esp_err_t sim7600_power_on(void);

/**
 * @brief Power off the SIM7600 module
 * @return ESP_OK on success
 */
esp_err_t sim7600_power_off(void);

/**
 * @brief Reset the SIM7600 module (power off then on)
 * @return ESP_OK on success
 */
esp_err_t sim7600_reset(void);

/**
 * @brief Send AT command and wait for response
 * @param cmd AT command string
 * @param response Buffer to store response
 * @param response_size Size of response buffer
 * @param timeout_ms Timeout in milliseconds
 * @return ESP_OK on success
 */
esp_err_t sim7600_send_at_cmd(const char *cmd, char *response, size_t response_size, uint32_t timeout_ms);

/**
 * @brief Check if modem is ready
 * @return ESP_OK if ready
 */
esp_err_t sim7600_check_ready(void);

/**
 * @brief Configure APN settings
 * @param apn_config APN configuration
 * @return ESP_OK on success
 */
esp_err_t sim7600_configure_apn(const sim7600_apn_config_t *apn_config);

/**
 * @brief Wait for network registration
 * @param timeout_ms Timeout in milliseconds
 * @return ESP_OK on success
 */
esp_err_t sim7600_wait_network_registration(uint32_t timeout_ms);

/**
 * @brief Get signal quality (RSSI)
 * @param rssi Pointer to store RSSI value
 * @return ESP_OK on success
 */
esp_err_t sim7600_get_signal_quality(int *rssi);

/**
 * @brief Open network connection
 * @return ESP_OK on success
 */
esp_err_t sim7600_network_open(void);

/**
 * @brief Ping a host to test connectivity
 * @param host Hostname or IP address to ping
 * @return ESP_OK on success
 */
esp_err_t sim7600_ping(const char *host);

/**
 * @brief Start MQTT service
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_start(void);

/**
 * @brief Stop MQTT service
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_stop(void);

/**
 * @brief Acquire MQTT client
 * @param client_id Client ID string
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_acquire_client(const char *client_id);

/**
 * @brief Release MQTT client
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_release_client(void);

/**
 * @brief Connect to MQTT broker
 * @param config MQTT configuration
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_connect(const sim7600_mqtt_config_t *config);

/**
 * @brief Disconnect from MQTT broker
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_disconnect(void);

/**
 * @brief Subscribe to MQTT topic
 * @param topic Topic string
 * @param qos QoS level
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_subscribe(const char *topic, sim7600_mqtt_qos_t qos);

/**
 * @brief Unsubscribe from MQTT topic
 * @param topic Topic string
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_unsubscribe(const char *topic);

/**
 * @brief Publish MQTT message
 * @param topic Topic string
 * @param payload Message payload
 * @param length Payload length
 * @param qos QoS level
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_publish(const char *topic, const uint8_t *payload, size_t length, sim7600_mqtt_qos_t qos);

/**
 * @brief Check if MQTT is connected
 * @param connected Pointer to store connection status
 * @return ESP_OK on success
 */
esp_err_t sim7600_mqtt_is_connected(bool *connected);

/**
 * @brief Set MQTT data received callback
 * @param callback Callback function
 */
void sim7600_set_mqtt_data_callback(sim7600_mqtt_data_cb_t callback);

/**
 * @brief Set network status callback
 * @param callback Callback function
 */
void sim7600_set_network_callback(sim7600_network_cb_t callback);

/**
 * @brief Process incoming data (call periodically)
 * @return ESP_OK on success
 */
esp_err_t sim7600_process(void);

#ifdef __cplusplus
}
#endif

#endif // SIM7600_DRIVER_H
