#include "time_manager.hpp"
#include "esp_sntp.h"
#include "esp_netif_sntp.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "TimeManager";

namespace contagem {

TimeManager::TimeManager() : m_initialized(false) {
    memset(m_ntp_server, 0, sizeof(m_ntp_server));
    memset(m_timezone, 0, sizeof(m_timezone));
}

TimeManager::~TimeManager() {
    if (m_initialized) {
        esp_netif_sntp_deinit();
    }
}

esp_err_t TimeManager::init(const char* ntp_server, const char* timezone) {
    if (!ntp_server || !timezone) return ESP_ERR_INVALID_ARG;
    
    strncpy(m_ntp_server, ntp_server, sizeof(m_ntp_server) - 1);
    strncpy(m_timezone, timezone, sizeof(m_timezone) - 1);

    ESP_LOGI(TAG, "Initializing SNTP with server: %s", m_ntp_server);
    
    // Set Timezone (POSIX format)
    setenv("TZ", m_timezone, 1);
    tzset();

    // Modern ESP-IDF v5.x Configuration
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG(m_ntp_server);
    
    // Set sync interval to 6 hours (21,600,000 ms)
    esp_sntp_set_sync_interval(21600000); 

    esp_err_t err = esp_netif_sntp_init(&config);
    if (err == ESP_OK) {
        m_initialized = true;
        ESP_LOGI(TAG, "Timezone set to: %s", m_timezone);
    } else {
        ESP_LOGE(TAG, "Failed to initialize SNTP: %s", esp_err_to_name(err));
    }

    return err;
}

esp_err_t TimeManager::wait_for_sync(uint32_t timeout_ms) {
    if (!m_initialized) return ESP_ERR_INVALID_STATE;

    ESP_LOGI(TAG, "Waiting for system time to be set...");
    
    // Use the modern sync wait function from esp_netif_sntp
    esp_err_t err = esp_netif_sntp_sync_wait(pdMS_TO_TICKS(timeout_ms));
    
    if (err == ESP_OK) {
        time_t now;
        struct tm timeinfo;
        time(&now);
        localtime_r(&now, &timeinfo);
        
        char strftime_buf[64];
        strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
        ESP_LOGI(TAG, "Time synchronized! Current time: %s", strftime_buf);
        return ESP_OK;
    } else {
        ESP_LOGE(TAG, "Failed to synchronize time within %lu ms", timeout_ms);
        return ESP_ERR_TIMEOUT;
    }
}

void TimeManager::get_timestamp_str(char* buffer, size_t size) {
    time_t now;
    time(&now);
    snprintf(buffer, size, "%lld", (long long)now);
}

bool TimeManager::is_synchronized() {
    // Check using the common esp_sntp_get_sync_status
    return (esp_sntp_get_sync_status() != SNTP_SYNC_STATUS_RESET);
}

} // namespace contagem
