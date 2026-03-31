#pragma once

#include "esp_camera.h"

/**
 * Camera Pin Definitions for DFRobot DFR1154 (ESP32-S3 AI Camera)
 * Based on DFRobot Wiki and official examples.
 */

#define DFR1154_CAM_PIN_PWDN    -1
#define DFR1154_CAM_PIN_RESET   -1
#define DFR1154_CAM_PIN_XCLK    5
#define DFR1154_CAM_PIN_SIOD    8
#define DFR1154_CAM_PIN_SIOC    9

#define DFR1154_CAM_PIN_D7      4
#define DFR1154_CAM_PIN_D6      6
#define DFR1154_CAM_PIN_D5      7
#define DFR1154_CAM_PIN_D4      14
#define DFR1154_CAM_PIN_D3      17
#define DFR1154_CAM_PIN_D2      21
#define DFR1154_CAM_PIN_D1      18
#define DFR1154_CAM_PIN_D0      16

#define DFR1154_CAM_PIN_VSYNC   1
#define DFR1154_CAM_PIN_HREF    2
#define DFR1154_CAM_PIN_PCLK    15

// Macro as used in official examples
#define DFR1154_CAMERA_CONFIG { \
    .pin_pwdn = DFR1154_CAM_PIN_PWDN, \
    .pin_reset = DFR1154_CAM_PIN_RESET, \
    .pin_xclk = DFR1154_CAM_PIN_XCLK, \
    .pin_sccb_sda = DFR1154_CAM_PIN_SIOD, \
    .pin_sccb_scl = DFR1154_CAM_PIN_SIOC, \
    .pin_d7 = DFR1154_CAM_PIN_D7, \
    .pin_d6 = DFR1154_CAM_PIN_D6, \
    .pin_d5 = DFR1154_CAM_PIN_D5, \
    .pin_d4 = DFR1154_CAM_PIN_D4, \
    .pin_d3 = DFR1154_CAM_PIN_D3, \
    .pin_d2 = DFR1154_CAM_PIN_D2, \
    .pin_d1 = DFR1154_CAM_PIN_D1, \
    .pin_d0 = DFR1154_CAM_PIN_D0, \
    .pin_vsync = DFR1154_CAM_PIN_VSYNC, \
    .pin_href = DFR1154_CAM_PIN_HREF, \
    .pin_pclk = DFR1154_CAM_PIN_PCLK, \
    .xclk_freq_hz = 20000000, \
    .ledc_timer = LEDC_TIMER_0, \
    .ledc_channel = LEDC_CHANNEL_0, \
    .pixel_format = PIXFORMAT_RGB565, \
    .frame_size = FRAMESIZE_QVGA, \
    .jpeg_quality = 12, \
    .fb_count = 15, \
    .fb_location = CAMERA_FB_IN_PSRAM, \
    .grab_mode = CAMERA_GRAB_LATEST, \
    .sccb_i2c_port = -1, \
}
