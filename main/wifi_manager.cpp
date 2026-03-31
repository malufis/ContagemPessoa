#include "wifi_manager.hpp"
#include "config.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include <string.h>

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

namespace contagem {

WiFiManager::WiFiManager() : 
    m_wifi_event_group(nullptr),
    m_retry_count(0),
    m_connected(false)
{
}

WiFiManager::~WiFiManager()
{
    if (m_wifi_event_group) {
        vEventGroupDelete(m_wifi_event_group);
    }
}

void WiFiManager::wifi_event_handler(void* arg, esp_event_base_t event_base,
                                     int32_t event_id, void* event_data)
{
    WiFiManager* instance = static_cast<WiFiManager*>(arg);
    
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        if (instance->m_retry_count < CONFIG_WIFI_MAXIMUM_RETRY) {
            esp_wifi_connect();
            instance->m_retry_count++;
            ESP_LOGI(TAG_WIFI, "Retry to connect to the AP");
        } else {
            xEventGroupSetBits(instance->m_wifi_event_group, WIFI_FAIL_BIT);
        }
        instance->m_connected = false;
        ESP_LOGI(TAG_WIFI, "Connect to the AP fail");
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG_WIFI, "Got IP:" IPSTR, IP2STR(&event->ip_info.ip));
        instance->m_retry_count = 0;
        instance->m_connected = true;
        xEventGroupSetBits(instance->m_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

esp_err_t WiFiManager::init(const char* ssid, const char* password)
{
    ESP_LOGI(TAG_WIFI, "Initializing WiFi in STA mode...");
    
    // Initialize NVS (if not already done by app_main)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    char nvs_ssid[32] = {0};
    char nvs_pass[64] = {0};
    
    // Try to load from NVS first
    if (load_credentials(nvs_ssid, nvs_pass) == ESP_OK) {
        ESP_LOGI(TAG_WIFI, "Loaded credentials from NVS: %s", nvs_ssid);
        ssid = nvs_ssid;
        password = nvs_pass;
    } else {
        ESP_LOGI(TAG_WIFI, "Using fallback credentials from CONFIG: %s", ssid ? ssid : "NULL");
    }

    if (!ssid) {
        ESP_LOGE(TAG_WIFI, "No SSID provided and NVS is empty!");
        return ESP_ERR_INVALID_ARG;
    }

    m_wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(esp_netif_init());
    esp_event_loop_create_default();
    
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &WiFiManager::wifi_event_handler,
                                                        this,
                                                        &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &WiFiManager::wifi_event_handler,
                                                        this,
                                                        &instance_got_ip));

    wifi_config_t wifi_config = {};
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    if (password) {
        strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);
        wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    } else {
        wifi_config.sta.threshold.authmode = WIFI_AUTH_OPEN;
    }

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    ESP_LOGI(TAG_WIFI, "STA mode started.");
    return ESP_OK;
}

esp_err_t WiFiManager::start_ap_mode(const char* ssid)
{
    ESP_LOGI(TAG_WIFI, "Starting WiFi in APSTA mode for config...");
    
    char ap_ssid[32];
    if (ssid) {
        strncpy(ap_ssid, ssid, sizeof(ap_ssid) - 1);
    } else {
        uint8_t mac[6];
        esp_read_mac(mac, ESP_MAC_WIFI_SOFTAP);
        snprintf(ap_ssid, sizeof(ap_ssid), "Observa_Cam_%02X%02X", mac[4], mac[5]);
    }

    // Prepare AP configuration
    wifi_config_t ap_config = {};
    strncpy((char*)ap_config.ap.ssid, ap_ssid, sizeof(ap_config.ap.ssid) - 1);
    ap_config.ap.channel = 1;
    ap_config.ap.max_connection = 4;
    ap_config.ap.authmode = WIFI_AUTH_OPEN; // Open for easy setup

    // We use APSTA mode so we can still try to connect to the old one if needed, 
    // but primarily so we can host the setup page.
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &ap_config));
    
    // Start AP DHCP server
    esp_netif_create_default_wifi_ap();
    
    ESP_LOGI(TAG_WIFI, "SoftAP started: SSID=%s, IP=192.168.4.1", ap_ssid);
    return ESP_OK;
}

esp_err_t WiFiManager::save_credentials(const char* ssid, const char* password)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) return err;

    err = nvs_set_str(my_handle, "wifi_ssid", ssid);
    if (err == ESP_OK) {
        err = nvs_set_str(my_handle, "wifi_pass", password);
    }
    
    if (err == ESP_OK) {
        err = nvs_commit(my_handle);
    }
    
    nvs_close(my_handle);
    return err;
}

esp_err_t WiFiManager::load_credentials(char* ssid, char* password)
{
    nvs_handle_t my_handle;
    esp_err_t err = nvs_open("storage", NVS_READONLY, &my_handle);
    if (err != ESP_OK) return err;

    size_t required_size;
    err = nvs_get_str(my_handle, "wifi_ssid", NULL, &required_size);
    if (err == ESP_OK) {
        err = nvs_get_str(my_handle, "wifi_ssid", ssid, &required_size);
    }
    
    if (err == ESP_OK) {
        err = nvs_get_str(my_handle, "wifi_pass", NULL, &required_size);
        if (err == ESP_OK) {
            err = nvs_get_str(my_handle, "wifi_pass", password, &required_size);
        }
    }

    nvs_close(my_handle);
    return err;
}

bool WiFiManager::is_connected()
{
    return m_connected;
}

esp_err_t WiFiManager::wait_for_connection(uint32_t timeout_ms)
{
    if (!m_wifi_event_group) return ESP_ERR_INVALID_STATE;

    EventBits_t bits = xEventGroupWaitBits(m_wifi_event_group,
            WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
            pdFALSE,
            pdFALSE,
            timeout_ms / portTICK_PERIOD_MS);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG_WIFI, "Connected to AP");
        return ESP_OK;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGI(TAG_WIFI, "Failed to connect to AP");
        return ESP_FAIL;
    } else {
        ESP_LOGE(TAG_WIFI, "UNEXPECTED EVENT");
        return ESP_ERR_TIMEOUT;
    }
}

esp_err_t WiFiManager::get_mac_address(char* mac_str)
{
    uint8_t mac[6];
    esp_err_t ret = esp_read_mac(mac, ESP_MAC_WIFI_STA);
    if (ret == ESP_OK) {
        sprintf(mac_str, "%02X:%02X:%02X:%02X:%02X:%02X",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    }
    return ret;
}

} // namespace contagem
