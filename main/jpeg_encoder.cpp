#include "jpeg_encoder.hpp"
#include "config.h"
#include "esp_log.h"
#include <stdlib.h>
#include <string.h>

namespace contagem {

JpegEncoder::JpegEncoder() : m_quality(80)
{
}

JpegEncoder::~JpegEncoder()
{
}

esp_err_t JpegEncoder::init(uint8_t quality)
{
    if (quality < 1 || quality > 100) {
        return ESP_ERR_INVALID_ARG;
    }
    
    m_quality = quality;
    ESP_LOGI(TAG_JPEG, "JPEG encoder initialized with quality %d", m_quality);
    
    return ESP_OK;
}

#include "esp_camera.h"

esp_err_t JpegEncoder::encode_frame(
    const uint8_t* rgb_data,
    uint16_t width,
    uint16_t height,
    uint8_t** jpeg_buffer,
    size_t* jpeg_size)
{
    if (!rgb_data || !jpeg_buffer || !jpeg_size) {
        return ESP_ERR_INVALID_ARG;
    }
    
    // fmt2jpg supports RGB565 and is available through esp_camera
    bool success = fmt2jpg(
        (uint8_t*)rgb_data,
        width * height * 2, // RGB565 = 2 bytes per pixel
        width,
        height,
        PIXFORMAT_RGB565,
        m_quality,
        jpeg_buffer,
        jpeg_size
    );
    
    if (!success) {
        ESP_LOGE(TAG_JPEG, "JPEG encoding failed");
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG_JPEG, "JPEG encoded: %u bytes (%dx%d)", 
             (uint32_t)*jpeg_size, width, height);
              
    return ESP_OK;
}

void JpegEncoder::set_quality(uint8_t quality)
{
    if (quality >= 1 && quality <= 100) {
        m_quality = quality;
        ESP_LOGI(TAG_JPEG, "JPEG quality set to %d", m_quality);
    }
}

void JpegEncoder::free_buffer(uint8_t* buffer)
{
    if (buffer) {
        free(buffer);
    }
}

} // namespace contagem
