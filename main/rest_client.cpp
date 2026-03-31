#include "rest_client.hpp"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include <string.h>
#include "config.h"

static const char *TAG_REST_CLIENT = "REST_CLIENT";

namespace contagem {

RestClient::RestClient()
{
    memset(m_server_url, 0, sizeof(m_server_url));
}

RestClient::~RestClient()
{
}

esp_err_t RestClient::init(const char* server_url)
{
    if (!server_url) {
        return ESP_ERR_INVALID_ARG;
    }
    
    strncpy(m_server_url, server_url, sizeof(m_server_url) - 1);
    ESP_LOGI(TAG_REST, "REST client initialized with URL: %s", m_server_url);
    
    return ESP_OK;
}

esp_err_t RestClient::post_detection(const char* json_payload)
{
    if (!json_payload) return ESP_ERR_INVALID_ARG;

    esp_http_client_config_t config = {};
    config.url = m_server_url;
    config.method = HTTP_METHOD_POST;
    config.timeout_ms = 20000;      // Increase to 20s for Cloudflare
    config.buffer_size = 1024;      // Handle HTTPS headers
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.user_agent = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36";
    config.auth_type = HTTP_AUTH_TYPE_NONE; // Prevents ESP-IDF from auto-throwing ESP_ERR_NOT_SUPPORTED on 401
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_header(client, "Connection", "close");

#ifdef REST_API_TOKEN
    static char auth_header[256];
    if (strlen(REST_API_TOKEN) > 0) {
        snprintf(auth_header, sizeof(auth_header), "Bearer %s", REST_API_TOKEN);
        ESP_LOGI(TAG_REST_CLIENT, "Injecting Authorization Header: [%s]", auth_header);
        esp_http_client_set_header(client, "Authorization", auth_header);
    }
#endif

    esp_http_client_set_post_field(client, json_payload, strlen(json_payload));
    ESP_LOGI(TAG_REST_CLIENT, "Sending REST Payload: %s", json_payload);

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status >= 200 && status < 300) {
            ESP_LOGI(TAG_REST_CLIENT, "REST Post Success: HTTP %d", status);
        } else {
            ESP_LOGE(TAG_REST_CLIENT, "REST Post Failed: HTTP %d (Authentication/Server Error)", status);
        }
    } else {
        ESP_LOGE(TAG_REST_CLIENT, "REST Post Failed (Network/TLS): %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}

esp_err_t RestClient::send_detection_data(
    const char* timestamp_str,
    const char* m_mac_address,
    uint32_t count,
    const char* base_name)
{
    char metadata[512];
    snprintf(metadata, sizeof(metadata), 
             "{\"timestamp\":\"%s\",\"mac_address\":\"%s\",\"count\":%lu,\"image\":\"%s.jpg\"}",
             timestamp_str, m_mac_address, count, base_name);
             
    return post_detection(metadata);
}

} // namespace contagem
