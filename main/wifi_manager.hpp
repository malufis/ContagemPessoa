#pragma once
#include "esp_wifi.h"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

namespace contagem {

/**
 * @brief WiFi Manager class for handling WiFi connectivity
 */
class WiFiManager {
public:
    WiFiManager();
    ~WiFiManager();

    /**
     * @brief Initialize WiFi (Try NVS first, then provided credentials)
     * @param ssid WiFi SSID (fallback)
     * @param password WiFi password (fallback)
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init(const char* ssid = nullptr, const char* password = nullptr);

    /**
     * @brief Start WiFi in Access Point mode for remote config
     * @param ssid SSID for AP (default is Observa_Cam_XXXX)
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t start_ap_mode(const char* ssid = nullptr);

    /**
     * @brief Save WiFi credentials to NVS
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t save_credentials(const char* ssid, const char* password);

    /**
     * @brief Load WiFi credentials from NVS
     * @return esp_err_t ESP_OK if found, ESP_ERR_NVS_NOT_FOUND otherwise
     */
    esp_err_t load_credentials(char* ssid, char* password);

    /**
     * @brief Check if WiFi is connected
     * @return true if connected, false otherwise
     */
    bool is_connected();

    /**
     * @brief Wait for WiFi connection
     * @param timeout_ms Timeout in milliseconds
     * @return esp_err_t ESP_OK on success, ESP_ERR_TIMEOUT on timeout
     */
    esp_err_t wait_for_connection(uint32_t timeout_ms);

    /**
     * @brief Get MAC address of the device
     * @param mac_str Buffer to store MAC address string (min 18 bytes)
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t get_mac_address(char* mac_str);

private:
    static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                   int32_t event_id, void* event_data);
    
    EventGroupHandle_t m_wifi_event_group;
    int m_retry_count;
    bool m_connected;
};

} // namespace contagem
