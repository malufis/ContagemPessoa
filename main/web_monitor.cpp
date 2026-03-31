#include "web_monitor.hpp"
#include "esp_log.h"
#include "esp_camera.h"
#include "esp_timer.h"
#include "dl_image_draw.hpp"
#include "cJSON.h"
#include "wifi_manager.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#define PART_BOUNDARY "123456789000000000000987654321"

static const char *TAG = "WebMonitor";

namespace contagem {

static WiFiManager* g_wifi_ptr = nullptr;

/**
 * @brief Simple handler to receive new WiFi credentials
 */
static esp_err_t wifi_post_handler(httpd_req_t *req)
{
    char buf[256];
    int ret, remaining = req->content_len;

    if (remaining >= sizeof(buf)) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Payload too large");
        return ESP_FAIL;
    }

    ret = httpd_req_recv(req, buf, remaining);
    if (ret <= 0) return ESP_FAIL;
    buf[ret] = '\0';

    cJSON *root = cJSON_Parse(buf);
    if (!root) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid JSON");
        return ESP_FAIL;
    }

    cJSON *ssid = cJSON_GetObjectItem(root, "ssid");
    cJSON *pass = cJSON_GetObjectItem(root, "password");

    if (ssid && pass && g_wifi_ptr) {
        ESP_LOGI(TAG, "Received new WiFi credentials: SSID=%s", ssid->valuestring);
        g_wifi_ptr->save_credentials(ssid->valuestring, pass->valuestring);
        
        httpd_resp_sendstr(req, "WiFi credentials saved! Device will restart in 3 seconds...");
        cJSON_Delete(root);
        
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_restart();
        return ESP_OK;
    }

    cJSON_Delete(root);
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing ssid or password");
    return ESP_FAIL;
}

struct FrameMsg {
    uint8_t* data;
    uint32_t width;
    uint32_t height;
    uint32_t count;
};

WebMonitor* g_web_monitor = nullptr;

WebMonitor::WebMonitor() : 
    m_server(nullptr), 
    m_jpeg_buf(nullptr), 
    m_jpeg_len(0), 
    m_last_count(0),
    m_encode_task(nullptr),
    m_frame_queue(nullptr),
    m_active_clients(0) 
{
    m_frame_mutex = xSemaphoreCreateMutex();
    m_frame_ready_sem = xSemaphoreCreateBinary();
    m_frame_queue = xQueueCreate(1, sizeof(FrameMsg));
}

WebMonitor::~WebMonitor() {
    stop();
    if (m_frame_mutex) vSemaphoreDelete(m_frame_mutex);
    if (m_frame_ready_sem) vSemaphoreDelete(m_frame_ready_sem);
    if (m_frame_queue) vQueueDelete(m_frame_queue);
    if (m_jpeg_buf) free(m_jpeg_buf);
}

void WebMonitor::process_and_broadcast_frame(const who::detect::WhoDetect::result_t& result, uint32_t current_count) {
    if (!m_server) return; 

    // 1. Draw bounding boxes on the original image buffer
    for (const auto& det : result.det_res) {
        std::vector<uint8_t> color = {0x07, 0xE0}; // Green
        dl::image::draw_hollow_rectangle(result.img, det.box[0], det.box[1], det.box[2], det.box[3], color, 2);
    }

    // 2. Offload JPEG encoding to background task
    // Copy the RGB frame to pass it to the encoder task
    size_t img_size = dl::image::get_img_byte_size(result.img);
    uint8_t* copy_buf = (uint8_t*)malloc(img_size);
    if (copy_buf) {
        memcpy(copy_buf, result.img.data, img_size);
        
        FrameMsg msg = {
            .data = copy_buf,
            .width = (uint32_t)result.img.width,
            .height = (uint32_t)result.img.height,
            .count = current_count
        };

        // Non-blocking send. If queue is full (encoding is too slow), 
        // we drop this frame for the web monitor to not block the AI.
        if (xQueueSend(m_frame_queue, &msg, 0) != pdTRUE) {
            free(copy_buf); // Drop frame
        }
    }
}

void WebMonitor::encode_task_func(void* pvParameters) {
    WebMonitor* self = (WebMonitor*)pvParameters;
    FrameMsg msg;
    ESP_LOGI(TAG, "JPEG Encode Task started");

    while (true) {
        if (xQueueReceive(self->m_frame_queue, &msg, portMAX_DELAY) == pdTRUE) {
            uint8_t* temp_jpeg_buf = nullptr;
            size_t temp_jpeg_len = 0;

            // Software JPEG encode (bottleneck offloaded from AI loop)
            bool compressed = fmt2jpg(
                msg.data,
                msg.width * msg.height * 2,
                msg.width,
                msg.height,
                PIXFORMAT_RGB565, 
                70, // Quality
                &temp_jpeg_buf,
                &temp_jpeg_len
            );

            // Give CPU 1 time to breathe and feed the Watchdog
            vTaskDelay(pdMS_TO_TICKS(10));


            // Important: Free the copy of the RGB frame
            free(msg.data);

            if (compressed && temp_jpeg_buf) {
                if (xSemaphoreTake(self->m_frame_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                    if (self->m_jpeg_buf) {
                        free(self->m_jpeg_buf);
                    }
                    self->m_jpeg_buf = temp_jpeg_buf;
                    self->m_jpeg_len = temp_jpeg_len;
                    self->m_last_count = msg.count;
                    xSemaphoreGive(self->m_frame_mutex);
                    
                    // Signal watchers that a new JPEG is ready
                    xSemaphoreGive(self->m_frame_ready_sem);
                } else {
                    free(temp_jpeg_buf);
                }
            }
        }
    }
}

static esp_err_t index_handler(httpd_req_t *req) {
    extern const unsigned char index_html_start[] asm("_binary_index_html_start");
    extern const unsigned char index_html_end[]   asm("_binary_index_html_end");
    size_t index_html_len = index_html_end - index_html_start;

    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, (const char *)index_html_start, index_html_len);
}

static esp_err_t frame_handler(httpd_req_t *req) {
    esp_err_t res = ESP_OK;

    if (g_web_monitor) {
        // Wait for a new frame (using binary semaphore)
        if (xSemaphoreTake(g_web_monitor->m_frame_ready_sem, pdMS_TO_TICKS(1000)) == pdTRUE) {
            uint8_t* jpeg_buf = nullptr;
            size_t jpeg_len = 0;
            
            if (xSemaphoreTake(g_web_monitor->m_frame_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                if (g_web_monitor->m_jpeg_buf) {
                    jpeg_buf = (uint8_t*)malloc(g_web_monitor->m_jpeg_len);
                    if (jpeg_buf) {
                        memcpy(jpeg_buf, g_web_monitor->m_jpeg_buf, g_web_monitor->m_jpeg_len);
                        jpeg_len = g_web_monitor->m_jpeg_len;
                    }
                }
                xSemaphoreGive(g_web_monitor->m_frame_mutex);
            }

            if (jpeg_buf) {
                httpd_resp_set_type(req, "image/jpeg");
                httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
                res = httpd_resp_send(req, (const char *)jpeg_buf, jpeg_len);
                free(jpeg_buf);
            } else {
                httpd_resp_send_404(req);
            }
        } else {
            httpd_resp_send_408(req); // Request timeout
        }
    }
    return res;
}

static esp_err_t count_api_handler(httpd_req_t *req) {
    char resp_str[100];
    uint32_t count = 0;
    
    if (g_web_monitor && xSemaphoreTake(g_web_monitor->m_frame_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        count = g_web_monitor->m_last_count;
        xSemaphoreGive(g_web_monitor->m_frame_mutex);
    }
    
    snprintf(resp_str, sizeof(resp_str), "{\"count\": %u}", (unsigned int)count);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
    return httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
}

static const httpd_uri_t uri_index = {
    .uri       = "/",
    .method    = HTTP_GET,
    .handler   = index_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t uri_frame = {
    .uri       = "/frame",
    .method    = HTTP_GET,
    .handler   = frame_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t uri_count_api = {
    .uri       = "/api/count",
    .method    = HTTP_GET,
    .handler   = count_api_handler,
    .user_ctx  = NULL
};

static const httpd_uri_t uri_wifi_setup = {
    .uri       = "/api/wifi",
    .method    = HTTP_POST,
    .handler   = wifi_post_handler,
    .user_ctx  = NULL
};

esp_err_t WebMonitor::start(WiFiManager* wifi_manager) {
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 10;
    config.stack_size = 8192; // Slightly larger stack for MJPEG logic

    ESP_LOGI(TAG, "Starting web monitor server on port: '%d'", config.server_port);
    esp_err_t err = httpd_start(&m_server, &config);
    if (err == ESP_OK) {
        g_wifi_ptr = wifi_manager;
        ESP_LOGI(TAG, "Registering URI handlers");
        httpd_register_uri_handler(m_server, &uri_index);
        httpd_register_uri_handler(m_server, &uri_frame);
        httpd_register_uri_handler(m_server, &uri_count_api);
        httpd_register_uri_handler(m_server, &uri_wifi_setup);
        
        // Run JPEG encode on Core 0 (low priority) — frees Core 1 entirely for AI inference
        xTaskCreatePinnedToCore(encode_task_func, "encode_task", 4096, this, 1, &m_encode_task, 0);
        
        g_web_monitor = this;
    } else {
        ESP_LOGE(TAG, "Error starting server: %s", esp_err_to_name(err));
    }
    return err;
}

bool WebMonitor::has_clients() {
    return m_active_clients > 0;
}

void WebMonitor::stop() {
    if (m_server) {
        httpd_stop(m_server);
        m_server = nullptr;
    }
    g_web_monitor = nullptr;
}

} // namespace contagem
