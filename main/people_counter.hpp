#pragma once
#include "who_detect.hpp"
#include "wifi_manager.hpp"
#include "rest_client.hpp"
#include "s3_uploader.hpp"
#include "jpeg_encoder.hpp"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include <time.h>
#include <list>

namespace contagem {

/**
 * @brief People Counter - Main detection and upload coordinator
 */
class PeopleCounter {
public:
    PeopleCounter(WiFiManager* wifi, RestClient* rest, S3Uploader* s3, JpegEncoder* jpeg);
    ~PeopleCounter();

    /**
     * @brief Initialize people counter
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init();

    /**
     * @brief Callback for detection results
     * @param result Detection result from who_detect
     */
    void on_detection_result(const who::detect::WhoDetect::result_t& result);

    /**
     * @brief Get current people count
     * @return uint32_t Number of people detected
     */
    uint32_t get_people_count() const { return m_current_people_count; }

    /**
     * @brief Get total detections processed
     * @return uint32_t Total number of detections
     */
    uint32_t get_total_detections() const { return m_total_detections; }

private:
    /**
     * @brief Count people from detection results
     * @param detections List of detection results
     * @return uint32_t Number of people detected
     */
    uint32_t count_people(const std::list<dl::detect::result_t>& detections);

    /**
     * @brief Check if should trigger upload (anti-spam logic)
     * @return bool true if should upload
     */
    bool should_trigger_upload();

    /**
     * @brief Process and upload detection
     * @param result Detection result with image data
     */
    void process_and_upload(const who::detect::WhoDetect::result_t& result);

    /**
     * @brief Generate filename for photo (MAC_timestamp)
     * @param filename_out Output buffer
     * @param size Buffer size
     */
    void generate_filename(char* filename_out, size_t size);

    /**
     * @brief Save detection to persistent storage
     * @param jpeg_buf Encoded JPEG buffer
     * @param size Buffer size
     * @param filename Base filename
     * @param count Person count
     * @param timestamp Capture timestamp
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t save_to_spiffs(const uint8_t* jpeg_buf, size_t size, const char* filename, uint32_t count, time_t timestamp);

    /**
     * @brief Process all pending uploads from SPIFFS
     */
    void process_pending_uploads();

    WiFiManager* m_wifi;
    RestClient* m_rest;
    S3Uploader* m_s3;
    JpegEncoder* m_jpeg;

    uint32_t m_current_people_count;
    uint32_t m_stable_people_count;
    uint32_t m_last_uploaded_count;
    time_t m_last_upload_time;
    uint32_t m_consecutive_detections;
    uint32_t m_total_detections;
    
    char m_mac_address[18];
    bool m_first_run;

    // Background processing
    struct upload_msg_t {
        char filename[64]; // Base filename without extension
        uint8_t* raw_frame; // PSRAM copy of the RGB565 frame
        uint16_t width;
        uint16_t height;
        uint32_t people_count;
        time_t timestamp;
    };
    
    QueueHandle_t m_upload_queue;
    TaskHandle_t m_task_handle;

    static void upload_task_wrapper(void* arg);
    void run_upload_task();
};

} // namespace contagem
