#pragma once
#include "esp_err.h"
#include <cstdint>

namespace contagem {

/**
 * @brief JPEG Encoder for converting RGB frames to JPEG
 */
class JpegEncoder {
public:
    JpegEncoder();
    ~JpegEncoder();

    /**
     * @brief Initialize JPEG encoder
     * @param quality JPEG quality (1-100)
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init(uint8_t quality = 80);

    /**
     * @brief Encode RGB565 frame to JPEG
     * @param rgb_data RGB565 pixel data
     * @param width Image width
     * @param height Image height
     * @param jpeg_buffer Output buffer pointer (will be allocated)
     * @param jpeg_size Output JPEG size
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t encode_frame(
        const uint8_t* rgb_data,
        uint16_t width,
        uint16_t height,
        uint8_t** jpeg_buffer,
        size_t* jpeg_size
    );

    /**
     * @brief Set JPEG quality
     * @param quality Quality value (1-100)
     */
    void set_quality(uint8_t quality);

    /**
     * @brief Free JPEG buffer allocated by encode_frame
     * @param buffer Buffer to free
     */
    void free_buffer(uint8_t* buffer);

private:
    uint8_t m_quality;
};

} // namespace contagem
