#pragma once

#include "esp_err.h"
#include "esp_http_server.h"
#include "who_detect.hpp"
#include <vector>

namespace contagem {

class WiFiManager;

/**
 * @brief Web Monitor Module
 * Serves a simple webpage and an MJPEG stream showing the camera feed with bounding boxes.
 */
class WebMonitor {
public:
    WebMonitor();
    ~WebMonitor();

    /**
     * @brief Start the HTTP server
     * @param wifi_manager Pointer to WiFiManager to handle credentials
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t start(WiFiManager* wifi_manager);

    /**
     * @brief Stop the HTTP server
     */
    void stop();

    /**
     * @brief Process a new frame and detection result, encode to JPEG and broadcast
     * @param result Detection result from WhoDetect
     */
    void process_and_broadcast_frame(const who::detect::WhoDetect::result_t& result, uint32_t current_count);

    /**
     * @brief Get the latest JPEG frame
     * @param out_buffer Pointer to receive the buffer pointer
     * @param out_len Pointer to receive the buffer length
     * @param timeout_ms Timeout to wait for a frame
     * @return esp_err_t ESP_OK if a frame was acquired
     */
    esp_err_t get_latest_frame(uint8_t** out_buffer, size_t* out_len, uint32_t timeout_ms);

    /**
     * @brief Release the latest frame after sending it
     */
    void release_frame();

    /**
     * @brief Internal task for encoding JPEG from RGB565 buffer
     */
    static void encode_task_func(void* pvParameters);

    // Stream status
    bool has_clients();

public:
    httpd_handle_t m_server;
    
    // Concurrency for frame buffer
    uint8_t* m_jpeg_buf;
    size_t m_jpeg_len;
    SemaphoreHandle_t m_frame_mutex;
    SemaphoreHandle_t m_frame_ready_sem;
    uint32_t m_last_count;

private:
    TaskHandle_t m_encode_task;
    QueueHandle_t m_frame_queue;
    volatile int m_active_clients;
};

// Global instance to access from C callbacks
extern WebMonitor* g_web_monitor;

} // namespace contagem
