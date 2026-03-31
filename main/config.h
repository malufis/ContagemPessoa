#pragma once

// ============================================================================
// WiFi Configuration
// ============================================================================
#define WIFI_SSID                CONFIG_WIFI_SSID
#define WIFI_PASSWORD            CONFIG_WIFI_PASSWORD
#define WIFI_MAXIMUM_RETRY       CONFIG_WIFI_MAXIMUM_RETRY
#define WIFI_CONNECTED_BIT       BIT0
#define WIFI_FAIL_BIT            BIT1

// = =========================================================================
// Time & NTP Configuration
// ============================================================================
#define NTP_SERVER               "pool.ntp.org"
#define TIMEZONE_BR              "BRT3BRST,M10.3.0,M2.3.0" // Brazil/Brasilia
#define NTP_SYNC_TIMEOUT_MS      15000

// ============================================================================
// REST API Configuration
// ============================================================================
#define REST_API_URL             CONFIG_REST_API_URL
#define REST_API_TIMEOUT_MS      CONFIG_REST_API_TIMEOUT_MS
#define REST_API_TOKEN           CONFIG_REST_API_TOKEN

// ============================================================================
// AWS S3 Configuration
// ============================================================================
#define S3_BUCKET_NAME           CONFIG_S3_BUCKET_NAME
#define S3_REGION                CONFIG_S3_REGION
#define S3_ENDPOINT              CONFIG_S3_ENDPOINT
#define S3_ACCESS_KEY_ID         CONFIG_S3_ACCESS_KEY_ID
#define S3_SECRET_ACCESS_KEY     CONFIG_S3_SECRET_ACCESS_KEY

// ============================================================================
// Detection Configuration
// ============================================================================
#define UPLOAD_INTERVAL_SEC      CONFIG_UPLOAD_INTERVAL_SEC
#define DETECTION_CONFIDENCE     CONFIG_DETECTION_CONFIDENCE
#define MIN_FRAMES_TO_TRIGGER    CONFIG_MIN_FRAMES_TO_TRIGGER
#define LUMA_BLACKOUT_THRESHOLD  20    // Adjust this based on "Luma Check" logs

// ============================================================================
// JPEG Configuration
// ============================================================================
#define JPEG_QUALITY             CONFIG_JPEG_QUALITY
#define JPEG_MAX_SIZE_KB         512  // Maximum JPEG size in KB

// ============================================================================
// System Configuration
// ============================================================================
#define DEVICE_NAME              "ContagemPessoa"
#define FIRMWARE_VERSION         "1.0.0"

// ============================================================================
// Task Priorities (FreeRTOS)
// (Higher number = higher priority)
// ============================================================================
#define PRIORITY_CAMERA          10      // Highest priority for DMA handling
#define PRIORITY_DETECTION       5       // High priority for AI models
#define PRIORITY_UPLOAD          3
#define PRIORITY_WIFI            5

// = =========================================================================
// Storage Configuration (SPIFFS)
// ============================================================================
#define SPIFFS_BASE_PATH         "/spiffs"
#define PENDING_DIR              "/spiffs/p"
#define MAX_PENDING_UPLOADS      20     // Max local detections to buffer

// ============================================================================
// Memory Configuration
// ============================================================================
#define UPLOAD_QUEUE_SIZE        3      // Max pending uploads
#define IMAGE_BUFFER_SIZE        (320 * 240 * 2)  // Max frame size in bytes

// ============================================================================
// Logging Tags
// ============================================================================
#define TAG_MAIN                 "MAIN"
#define TAG_WIFI                 "WIFI"
#define TAG_REST                 "REST"
#define TAG_S3                   "S3"
#define TAG_JPEG                 "JPEG"
#define TAG_COUNTER              "COUNTER"
