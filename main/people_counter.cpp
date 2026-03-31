#include "people_counter.hpp"
#include "config.h"
#include "esp_log.h"
#include "esp_spiffs.h"
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/unistd.h>
#include <sys/stat.h>

namespace contagem {

PeopleCounter::PeopleCounter(WiFiManager* wifi, RestClient* rest, 
                            S3Uploader* s3, JpegEncoder* jpeg) :
    m_wifi(wifi),
    m_rest(rest),
    m_s3(s3),
    m_jpeg(jpeg),
    m_current_people_count(0),
    m_stable_people_count(0),
    m_last_uploaded_count(0),
    m_last_upload_time(0),
    m_consecutive_detections(0),
    m_total_detections(0),
    m_first_run(true)
{
    memset(m_mac_address, 0, sizeof(m_mac_address));
}

PeopleCounter::~PeopleCounter()
{
}

esp_err_t PeopleCounter::init()
{
    // Get MAC address for device identification
    if (m_wifi) {
        m_wifi->get_mac_address(m_mac_address);
        ESP_LOGI(TAG_COUNTER, "Device MAC: %s", m_mac_address);
    }
    
    // Create the upload queue (limit 1 to avoid memory bloat)
    m_upload_queue = xQueueCreate(1, sizeof(upload_msg_t));
    if (m_upload_queue == NULL) {
        ESP_LOGE(TAG_COUNTER, "Failed to create upload queue");
        return ESP_ERR_NO_MEM;
    }

    // Start background task (Core 0 to avoid IA interference on Core 1)
    xTaskCreatePinnedToCore(
        upload_task_wrapper,
        "UploadTask",
        16384, // Increased to 16KB for safe HTTPS/mbedTLS operations
        this,
        PRIORITY_WIFI,
        &m_task_handle,
        0 // Core 0
    );

    ESP_LOGI(TAG_COUNTER, "People counter initialized with background uploader");
    return ESP_OK;
}

void PeopleCounter::on_detection_result(const who::detect::WhoDetect::result_t& result)
{
    m_total_detections++;
    
    // 1. Blackout Filter (Sample Brightness)
    uint32_t total_brightness = 0;
    uint32_t samples = 0;
    if (result.img.data) {
        uint16_t* pixels = (uint16_t*)result.img.data;
        size_t num_pixels = result.img.width * result.img.height;
        // Sample every 50th pixel to calculate average brightness
        for (size_t i = 0; i < num_pixels; i += 50) {
            uint16_t p = pixels[i];
            // RGB565 estimation: R(5), G(6), B(5) => (R+G+B)/3
            uint8_t r = (p >> 11) & 0x1F;
            uint8_t g = (p >> 5) & 0x3F;
            uint8_t b = p & 0x1F;
            total_brightness += (r + (g >> 1) + b); 
            samples++;
        }
    }
    uint32_t avg_brightness = samples > 0 ? (total_brightness / samples) : 0;
    ESP_LOGI(TAG_COUNTER, "Luma Check: Avg Brightness=%lu", avg_brightness);

    // 2. Count people in current frame
    uint32_t count = count_people(result.det_res);
    
    // Force 0 count if pitch black/lens covered to prevent noise false positives
    if (avg_brightness < LUMA_BLACKOUT_THRESHOLD) {
        count = 0;
    }
    
    m_current_people_count = count;
    
    // 2. Advanced Asymmetric Hysteresis
    static uint32_t last_raw_count = 0;
    if (count == last_raw_count) {
        m_consecutive_detections++;
    } else {
        m_consecutive_detections = 1;
        last_raw_count = count;
    }

    // Fast detection (3 frames), Slow clear (15 frames) to prevent flickering dropouts
    uint32_t required_frames = MIN_FRAMES_TO_TRIGGER;
    if (count == 0 && m_stable_people_count > 0) {
        required_frames = MIN_FRAMES_TO_TRIGGER * 5; 
    }

    if (m_consecutive_detections >= required_frames) {
        m_stable_people_count = count;
        
        // 3. Trigger upload if stable count changed
        if (should_trigger_upload()) {
            ESP_LOGI(TAG_COUNTER, "\n\n======================================================\n"
                                  "   [ALERTA DE MOVIMENTO] -> CONTAGEM: %lu PESSOA(S)   \n"
                                  "======================================================\n", 
                     m_stable_people_count);
            char filename[64];
            generate_filename(filename, sizeof(filename));
            
            // Mark first run as completed after first trigger
            m_first_run = false;
            m_last_uploaded_count = m_stable_people_count;

            // Snap raw frame to PSRAM (High Speed)
            size_t frame_size = result.img.width * result.img.height * 2;
            uint8_t* raw_copy = (uint8_t*)heap_caps_malloc(frame_size, MALLOC_CAP_SPIRAM);
            
            if (raw_copy) {
                memcpy(raw_copy, result.img.data, frame_size);
                
                upload_msg_t msg;
                strncpy(msg.filename, filename, sizeof(msg.filename) - 1);
                msg.raw_frame = raw_copy;
                msg.width = result.img.width;
                msg.height = result.img.height;
                msg.people_count = m_stable_people_count;
                msg.timestamp = time(nullptr);

                if (xQueueSend(m_upload_queue, &msg, 0) != pdTRUE) {
                    ESP_LOGD(TAG_COUNTER, "Upload task busy, dropping frame to maintain core loop speed");
                    heap_caps_free(raw_copy);
                }
            } else {
                ESP_LOGE(TAG_COUNTER, "Failed to allocate PSRAM buffer for trigger");
            }
        }
    }

    if (m_total_detections % 20 == 0) {
        ESP_LOGI(TAG_COUNTER, "Status: Detected=%lu, Stable=%lu, LastUploaded=%lu", 
                 count, m_stable_people_count, m_last_uploaded_count);
    }
}

uint32_t PeopleCounter::count_people(const std::list<dl::detect::result_t>& detections)
{
    uint32_t count = 0;
    for (const auto& detection : detections) {
        if (detection.score >= (DETECTION_CONFIDENCE / 100.0f)) {
            count++;
        }
    }
    return count;
}

bool PeopleCounter::should_trigger_upload()
{
    if (m_first_run && m_stable_people_count > 0) {
        return true;
    }

    // Change trigger: when stable count differs from what we already sent to cloud
    if (m_stable_people_count != m_last_uploaded_count) {
        return true;
    }
    
    return false;
}

void PeopleCounter::upload_task_wrapper(void* arg)
{
    ((PeopleCounter*)arg)->run_upload_task();
}

void PeopleCounter::run_upload_task()
{
    upload_msg_t msg;
    ESP_LOGI(TAG_COUNTER, "Persistent Upload Task started");

    // Pre-processing check at boot
    process_pending_uploads();

    while (true) {
        // Wait for a new trigger or periodically check
        if (xQueueReceive(m_upload_queue, &msg, pdMS_TO_TICKS(30000)) == pdTRUE) {
            ESP_LOGI(TAG_COUNTER, "Background processing for detection: %s", msg.filename);
            
            // 1. Encode to JPEG (Offloaded from AI thread)
            uint8_t* jpeg_buffer = nullptr;
            size_t jpeg_size = 0;
            if (m_jpeg) {
                esp_err_t err = m_jpeg->encode_frame(
                    (const uint8_t*)msg.raw_frame,
                    msg.width,
                    msg.height,
                    &jpeg_buffer,
                    &jpeg_size
                );
                
                if (err == ESP_OK) {
                    // 2. Save to SPIFFS Persistence
                    if (save_to_spiffs(jpeg_buffer, jpeg_size, msg.filename, msg.people_count, msg.timestamp) == ESP_OK) {
                        // All good, storage is ready
                    }
                    m_jpeg->free_buffer(jpeg_buffer);
                }
            }
            // Cleanup PSRAM RAW frame
            heap_caps_free(msg.raw_frame);
        }
        
        process_pending_uploads();
    }
}

void PeopleCounter::process_pending_uploads()
{
    // Block if offline to save processing
    if (m_wifi && !m_wifi->is_connected()) {
        return;
    }

    DIR* dir = opendir(PENDING_DIR);
    if (!dir) return;

    // Optional: Pre-count the files to show a clear backup status log
    int pending_count = 0;
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        if (strstr(entry->d_name, ".json")) pending_count++;
    }
    
    if (pending_count > 0) {
        ESP_LOGW(TAG_COUNTER, "\n[BACKUP OFFLINE] %d fotos na fila aguardando envio para a nuvem...", pending_count);
    } else {
        closedir(dir);
        return; // Empty queue
    }

    // Reset directory pointer to process
    rewinddir(dir);

    while ((entry = readdir(dir)) != NULL) {
        // Find .json files which contain the metadata
        if (strstr(entry->d_name, ".json")) {
            char base_name[64];
            strncpy(base_name, entry->d_name, sizeof(base_name));
            char* dot = strrchr(base_name, '.');
            if (dot) *dot = '\0';

            char json_path[128], jpeg_path[128];
            snprintf(json_path, sizeof(json_path), "%s/%s.json", PENDING_DIR, base_name);
            snprintf(jpeg_path, sizeof(jpeg_path), "%s/%s.jpg", PENDING_DIR, base_name);

            ESP_LOGI(TAG_COUNTER, "Attempting to upload: %s", base_name);

            // Read JSON metadata (count and timestamp)
            FILE* f_json = fopen(json_path, "r");
            uint32_t count = 0;
            long long timestamp = 0;
            if (f_json) {
                fscanf(f_json, "%lu %lld", &count, &timestamp);
                fclose(f_json);
            }
            
            FILE* f_jpg = fopen(jpeg_path, "r");
            if (!f_jpg) {
                unlink(json_path); // Orphaned JSON
                continue;
            }
            
            fseek(f_jpg, 0, SEEK_END);
            size_t size = ftell(f_jpg);
            fseek(f_jpg, 0, SEEK_SET);
            
            uint8_t* jpeg_buf = (uint8_t*)heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
            if (jpeg_buf) {
                fread(jpeg_buf, 1, size, f_jpg);
                fclose(f_jpg);

                // 1. Upload JPEG Image to S3 (Folder /2/images/)
                char s3_filename[128];
                snprintf(s3_filename, sizeof(s3_filename), "2/images/%s.jpg", base_name);
                
                esp_err_t err = m_s3->upload_image(jpeg_buf, size, s3_filename, NULL, 0); // No URL out needed, we build it
                if (err == ESP_OK) {
                    // 2. Notify Observa Dashboard API v1
                    char metadata[1024];
                    char timestamp_str[32];
                    snprintf(timestamp_str, sizeof(timestamp_str), "%lld", (long long)timestamp); // Use actual capture timestamp from file

                    // Build JSON as requested: {timestamp, mac_address, count, image}
                    // image field uses only MAC (no timestamp) as requested
                    char mac_clean[13] = {0};
                    int mac_j = 0;
                    for (int mac_i = 0; m_mac_address[mac_i] != '\0' && mac_j < 12; mac_i++) {
                        if (m_mac_address[mac_i] != ':') mac_clean[mac_j++] = m_mac_address[mac_i];
                    }
                    snprintf(metadata, sizeof(metadata), 
                            "{\"timestamp\":\"%s\",\"mac_address\":\"%s\",\"count\":%lu,\"image\":\"%s.jpg\"}",
                            timestamp_str, m_mac_address, count, mac_clean);
                    
                    if (m_rest->post_detection(metadata) == ESP_OK) {
                        ESP_LOGI(TAG_COUNTER, "Succesfully uploaded to Observa Dashboard: %s", base_name);
                        // 3. Delete files only on complete success
                        unlink(json_path);
                        unlink(jpeg_path);
                    } else {
                        ESP_LOGW(TAG_COUNTER, "Observa API v1 notification failed for %s, will retry", base_name);
                        vTaskDelay(pdMS_TO_TICKS(1000));
                    }
                } else {
                    ESP_LOGW(TAG_COUNTER, "S3 upload failed for %s, will retry", base_name);
                    // Add delay on failure to prevent core starvation
                    vTaskDelay(pdMS_TO_TICKS(1000));
                }
                heap_caps_free(jpeg_buf);
            } else {
                fclose(f_jpg);
                ESP_LOGE(TAG_COUNTER, "Memory allocation failed for JPEG buffer");
                break; // Stop processing for now
            }
        }
    }
    closedir(dir);
}

esp_err_t PeopleCounter::save_to_spiffs(const uint8_t* jpeg_buf, size_t size, const char* filename, uint32_t count, time_t timestamp)
{
    char json_path[128], jpeg_path[128];
    snprintf(json_path, sizeof(json_path), "%s/%s.json", PENDING_DIR, filename);
    snprintf(jpeg_path, sizeof(jpeg_path), "%s/%s.jpg", PENDING_DIR, filename);

    // Save JPEG
    FILE* f_jpg = fopen(jpeg_path, "wb");
    if (!f_jpg) {
        ESP_LOGE(TAG_COUNTER, "Failed to create JPEG file: %s", jpeg_path);
        return ESP_FAIL;
    }
    fwrite(jpeg_buf, 1, size, f_jpg);
    fclose(f_jpg);

    // Save JSON metadata (count and timestamp)
    FILE* f_json = fopen(json_path, "w");
    if (!f_json) {
        unlink(jpeg_path);
        ESP_LOGE(TAG_COUNTER, "Failed to create JSON file: %s", json_path);
        return ESP_FAIL;
    }
    fprintf(f_json, "%lu %lld", count, (long long)timestamp);
    fclose(f_json);

    ESP_LOGI(TAG_COUNTER, "Saved detection locally: %s", filename);
    return ESP_OK;
}

void PeopleCounter::generate_filename(char* filename_out, size_t size)
{
    time_t now;
    time(&now);
    
    // Convert MAC from AA:BB:CC:DD:EE:FF to AABBCCDDEEFF
    char mac_clean[13];
    int j = 0;
    for (int i = 0; m_mac_address[i] != '\0' && j < 12; i++) {
        if (m_mac_address[i] != ':') {
            mac_clean[j++] = m_mac_address[i];
        }
    }
    mac_clean[j] = '\0';
    
    // Format: AABBCCDDEEFF_timestamp (no extension)
    snprintf(filename_out, size, "%s_%lld", mac_clean, (long long)now);
}

} // namespace contagem
