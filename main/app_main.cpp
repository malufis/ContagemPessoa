/*
 * Contagem de Pessoas - ESP32-S3 Camera Application
 * 
 * Sistema de contagem de pessoas usando ESP32-S3 com câmera embarcada.
 * Utiliza detecção de pedestres e envia dados para servidor REST + AWS S3.
 * 
 * Componentes principais:
 * - Frame capture pipeline (esp-who)
 * - Pedestrian detection (esp-dl)
 * - WiFi connectivity
 * - REST API client
 * - AWS S3 uploader
 * - JPEG encoder
 */

#include "frame_cap_pipeline.hpp"
#include "people_counter.hpp"
#include "wifi_manager.hpp"
#include "rest_client.hpp"
#include "s3_uploader.hpp"
#include "jpeg_encoder.hpp"
#include "web_monitor.hpp"
#include "time_manager.hpp"
#include "config.h"

#include "who_detect.hpp"
#include "human_face_detect.hpp"
#include "esp_log.h"
#include "esp_spiffs.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <sys/stat.h>

#include <functional>

using namespace who::frame_cap;
using namespace who::detect;
using namespace contagem;

static const char *TAG = TAG_MAIN;

// Global instances
static WiFiManager* g_wifi = nullptr;
static RestClient* g_rest_client = nullptr;
static S3Uploader* g_s3_uploader = nullptr;
static JpegEncoder* g_jpeg_encoder = nullptr;
static TimeManager* g_time_manager = nullptr;
static PeopleCounter* g_people_counter = nullptr;
static WhoDetect* g_detect = nullptr;

/**
 * @brief Initialize all components
 */
static esp_err_t init_components()
{
    esp_err_t ret;
    
    ESP_LOGI(TAG, "=== Contagem de Pessoas System ===");
    ESP_LOGI(TAG, "Firmware Version: %s", FIRMWARE_VERSION);
    ESP_LOGI(TAG, "Device: %s", DEVICE_NAME);
    ESP_LOGI(TAG, "==================================");
    
    // Initialize SPIFFS for persistent storage
    ESP_LOGI(TAG, "Initializing SPIFFS...");
    esp_vfs_spiffs_conf_t conf = {
      .base_path = SPIFFS_BASE_PATH,
      .partition_label = NULL,
      .max_files = 5,
      .format_if_mount_failed = true
    };
    ret = esp_vfs_spiffs_register(&conf);
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount or format filesystem");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Failed to find SPIFFS partition");
        } else {
            ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
        }
    } else {
        size_t total = 0, used = 0;
        ret = esp_spiffs_info(conf.partition_label, &total, &used);
        if (ret == ESP_OK) {
            ESP_LOGI(TAG, "Partition size: total: %d, used: %d", total, used);
        }
        
        // Create pending directory if not exists
        struct stat st;
        if (stat(PENDING_DIR, &st) != 0) {
            mkdir(PENDING_DIR, 0700);
            ESP_LOGI(TAG, "Created directory: %s", PENDING_DIR);
        }
    }
    
    // 2. Initialize WiFi
    g_wifi = new WiFiManager();
    g_wifi->init(CONFIG_WIFI_SSID, CONFIG_WIFI_PASSWORD);
    
    // Wait for WiFi connection with timeout
    ESP_LOGI(TAG, "Waiting 10s for WiFi connection...");
    bool wifi_connected = (g_wifi->wait_for_connection(10000) == ESP_OK);

    if (!wifi_connected) {
        ESP_LOGW(TAG, "WiFi connection failed! Starting Setup Mode (Access Point)...");
        g_wifi->start_ap_mode(); 
        // In AP mode, we proceed but skip NTP for now
    }
    
    // 3. Initialize Time via NTP (only if connected)
    g_time_manager = new TimeManager();
    if (wifi_connected) {
        if (g_time_manager->init(NTP_SERVER, TIMEZONE_BR) == ESP_OK) {
            g_time_manager->wait_for_sync(5000); // 5s timeout
        }
    }
    
    // Initialize Web Monitor (always start it for local config or monitoring)
    WebMonitor* web_monitor = new WebMonitor();
    if (web_monitor) {
        ret = web_monitor->start(g_wifi);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to start Web Monitor: %d", ret);
        } else {
            ESP_LOGI(TAG, "Web Monitor started successfully");
            if (!wifi_connected) {
                ESP_LOGW(TAG, "--- SETUP MODE ACTIVE ---");
                ESP_LOGW(TAG, "Connect to 'Observa_Cam_XXXX' and POST to http://192.168.4.1/api/wifi");
            }
        }
    }
    
    // Initialize REST Client
    g_rest_client = new RestClient();
    ret = g_rest_client->init(REST_API_URL);
    
    // Initialize S3 Uploader
    g_s3_uploader = new S3Uploader();
    if (!g_s3_uploader) {
        ESP_LOGE(TAG, "Failed to create S3 uploader");
        return ESP_ERR_NO_MEM;
    }
    ret = g_s3_uploader->init(S3_BUCKET_NAME, S3_REGION, S3_ACCESS_KEY_ID, S3_SECRET_ACCESS_KEY);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "S3 uploader init returned: %d (will be implemented in Phase 4)", ret);
    }
    
    // Initialize JPEG Encoder
    g_jpeg_encoder = new JpegEncoder();
    if (!g_jpeg_encoder) {
        ESP_LOGE(TAG, "Failed to create JPEG encoder");
        return ESP_ERR_NO_MEM;
    }
    ret = g_jpeg_encoder->init(JPEG_QUALITY);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "JPEG encoder init returned: %d (will be implemented in Phase 3)", ret);
    }
    
    // Initialize People Counter
    g_people_counter = new PeopleCounter(g_wifi, g_rest_client, g_s3_uploader, g_jpeg_encoder);
    if (!g_people_counter) {
        ESP_LOGE(TAG, "Failed to create people counter");
        return ESP_ERR_NO_MEM;
    }
    ret = g_people_counter->init();
    ESP_ERROR_CHECK(ret);
    
    ESP_LOGI(TAG, "All components initialized successfully");
    return ESP_OK;
}

#include "pedestrian_detect.hpp"

/**
 * @brief Create and configure pedestrian detection model (YOLO)
 */
static dl::detect::Detect* get_detection_model()
{
    ESP_LOGI(TAG, "Creating YOLO detection model for pedestrians...");
    
    // PedestrianDetect uses YOLOv8/v11 under the hood
    // Set lazy_load to false to load model into PSRAM/ROM immediately
    auto model = new PedestrianDetect(
        static_cast<PedestrianDetect::model_type_t>(0), // Default YOLO model
        false 
    );
    
    if (model) {
        model->set_score_thr(0.5f); // 50% confidence threshold
        ESP_LOGI(TAG, "YOLO Pedestrian model created successfully");
    } else {
        ESP_LOGE(TAG, "Failed to create YOLO Pedestrian model");
    }
    
    return model;
}

/**
 * @brief Main application entry point
 */
extern "C" void app_main(void)
{
    // Set main task priority
    vTaskPrioritySet(xTaskGetCurrentTaskHandle(), PRIORITY_WIFI);
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "╔════════════════════════════════════════╗");
    ESP_LOGI(TAG, "║   ESP32-S3 People Counter System      ║");
    ESP_LOGI(TAG, "║   Contagem de Pessoas em Sala          ║");
    ESP_LOGI(TAG, "╚════════════════════════════════════════╝");
    ESP_LOGI(TAG, "");
    
    // Initialize components
    esp_err_t ret = init_components();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize components: %d", ret);
        return;
    }
    
    // Initialize BSP peripherals
#ifdef BSP_BOARD_ESP32_S3_EYE
    ESP_LOGI(TAG, "Initializing ESP32-S3-EYE board peripherals...");
    ESP_ERROR_CHECK(bsp_leds_init());
    ESP_ERROR_CHECK(bsp_led_set(BSP_LED_GREEN, false));  // Turn off green LED
    ESP_LOGI(TAG, "Board peripherals initialized");
#endif
    
    // Create frame capture pipeline for ESP32-S3 DVP camera
    ESP_LOGI(TAG, "Setting up camera frame capture pipeline...");
#if CONFIG_IDF_TARGET_ESP32S3
    auto frame_cap = get_dvp_frame_cap_pipeline();
#else
    #error "Only ESP32-S3 is supported in Phase 1"
#endif
    
    if (!frame_cap) {
        ESP_LOGE(TAG, "Failed to create frame capture pipeline");
        return;
    }
    ESP_LOGI(TAG, "Frame capture pipeline created");
    
    // Create detection instance
    ESP_LOGI(TAG, "Setting up pedestrian detection...");
    auto frame_cap_node = frame_cap->get_node("FrameCapFetch");
    g_detect = new WhoDetect("PedestrianDetect", frame_cap_node);
    
    if (!g_detect) {
        ESP_LOGE(TAG, "Failed to create detection instance");
        return;
    }
    
    // Set detection model (created later to avoid memory fragmentation)
    auto model = get_detection_model();
    g_detect->set_model(model);
    
    // Configure detection callback
    ESP_LOGI(TAG, "Configuring detection callback...");
    g_detect->set_detect_result_cb([](const WhoDetect::result_t& result) {
        uint32_t count = 0;
        if (g_people_counter) {
            g_people_counter->on_detection_result(result);
            count = g_people_counter->get_people_count();
        }
        // Only process web frame if someone is actually watching (saves Core 1 for AI)
        if (g_web_monitor && g_web_monitor->has_clients()) {
            g_web_monitor->process_and_broadcast_frame(result, count);
        }

        // Minimal yield to keep IDLE watchdog happy (was 50ms)
        vTaskDelay(pdMS_TO_TICKS(10));
    });
    
    // Start all tasks
    ESP_LOGI(TAG, "Starting detection tasks...");
    
    // Start frame capture
    for (const auto &node : frame_cap->get_all_nodes()) {
        if (!node->run(4096, PRIORITY_CAMERA, 0)) {
            ESP_LOGE(TAG, "Failed to start frame capture node");
            return;
        }
    }
    
    // Start detection task with increased stack size for S3 upload operations
    if (!g_detect->run(10240, PRIORITY_DETECTION, 1)) {
        ESP_LOGE(TAG, "Failed to start detection task");
        return;
    }
    
    ESP_LOGI(TAG, "");
    ESP_LOGI(TAG, "╔════════════════════════════════════════╗");
    ESP_LOGI(TAG, "║  System started successfully!          ║");
    ESP_LOGI(TAG, "║  Monitoring for people...              ║");
    ESP_LOGI(TAG, "╚════════════════════════════════════════╝");
    ESP_LOGI(TAG, "");
    
    // Main loop - monitor system status
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(10000));  // Log status every 10 seconds
        
        if (g_people_counter) {
            ESP_LOGI(TAG, "Status: Total detections=%lu, Current count=%lu",
                     g_people_counter->get_total_detections(),
                     g_people_counter->get_people_count());
        }
    }
}
