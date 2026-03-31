#pragma once
#include "esp_err.h"
#include <time.h>

namespace contagem {

/**
 * @brief TimeManager - Handles NTP synchronization and timezone
 */
class TimeManager {
public:
    TimeManager();
    ~TimeManager();

    /**
     * @brief Initialize SNTP and set timezone
     * @param ntp_server Primary NTP server address
     * @param timezone POSIX timezone string
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init(const char* ntp_server, const char* timezone);

    /**
     * @brief Block until time is synchronized
     * @param timeout_ms Max time to wait in milliseconds
     * @return esp_err_t ESP_OK if synchronized, ESP_ERR_TIMEOUT otherwise
     */
    esp_err_t wait_for_sync(uint32_t timeout_ms);

    /**
     * @brief Get current timestamp as string
     * @param buffer Output buffer
     * @param size Buffer size
     */
    void get_timestamp_str(char* buffer, size_t size);

    /**
     * @brief Check if time is currently synchronized
     */
    bool is_synchronized();

private:
    char m_ntp_server[64];
    char m_timezone[64];
    bool m_initialized;
};

} // namespace contagem
