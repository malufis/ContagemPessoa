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
#include "config.h"

#include "who_detect.hpp"
#include "pedestrian_detect.hpp"
#include "bsp/esp-bsp.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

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
    
    // Initialize WiFi Manager
    g_wifi = new WiFiManager();
    if (!g_wifi) {
        ESP_LOGE(TAG, "Failed to create WiFi manager");
        return ESP_ERR_NO_MEM;
    }
    
    // Note: WiFi initialization will be implemented in Phase 2
    ESP_LOGI(TAG, "WiFi manager created (initialization pending Phase 2)");
    
    // Initialize REST Client
    g_rest_client = new RestClient();
    if (!g_rest_client) {
        ESP_LOGE(TAG, "Failed to create REST client");
        return ESP_ERR_NO_MEM;
    }
    ret = g_rest_client->init(REST_API_URL);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "REST client init returned: %d (will be implemented in Phase 2)", ret);
    }
    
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

/**
 * @brief Create and configure pedestrian detection model
 */
static dl::detect::Detect* get_detection_model()
{
    ESP_LOGI(TAG, "Creating pedestrian detection model...");
    
    // Create pedestrian detection model
    // Model configuration will be set via menuconfig
    auto model = new PedestrianDetect(
        static_cast<PedestrianDetect::model_type_t>(CONFIG_DEFAULT_PEDESTRIAN_DETECT_MODEL),
        false  // Don't load from flash yet
    );
    
    if (model) {
        ESP_LOGI(TAG, "Pedestrian detection model created successfully");
    } else {
        ESP_LOGE(TAG, "Failed to create pedestrian detection model");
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
        if (g_people_counter) {
            g_people_counter->on_detection_result(result);
        }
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
    
    // Start detection task
    if (!g_detect->run(2560, PRIORITY_DETECTION, 1)) {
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
