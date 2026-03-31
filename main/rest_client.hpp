#pragma once
#include "esp_err.h"
#include <cstdint>
#include <time.h>

namespace contagem {

/**
 * @brief REST API Client for sending detection data
 */
class RestClient {
public:
    RestClient();
    ~RestClient();

    /**
     * @brief Initialize REST client with server URL
     * @param server_url Base URL of the REST API server
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init(const char* server_url);

    /**
     * @brief Send detection data to REST API
     * @param timestamp_str Detection timestamp
     * @param mac_address Device MAC address
     * @param photo_url URL of the uploaded photo
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t send_detection_data(
        const char* timestamp_str,
        const char* mac_address,
        uint32_t count,
        const char* base_name
    );

    /**
     * @brief Post raw JSON payload to REST API
     * @param json_payload JSON string to send
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t post_detection(const char* json_payload);

private:
    char m_server_url[256];
};

} // namespace contagem
