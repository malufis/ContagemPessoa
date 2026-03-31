#pragma once
#include "esp_err.h"
#include <cstdint>

namespace contagem {

/**
 * @brief S3 Uploader for uploading images to AWS S3
 */
class S3Uploader {
public:
    S3Uploader();
    ~S3Uploader();

    /**
     * @brief Initialize S3 uploader with credentials
     * @param bucket_name S3 bucket name
     * @param region AWS region
     * @param access_key AWS access key (optional if using presigned URLs)
     * @param secret_key AWS secret key (optional if using presigned URLs)
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t init(const char* bucket_name, const char* region,
                   const char* access_key = nullptr, const char* secret_key = nullptr);

    /**
     * @brief Upload JPEG image to S3
     * @param jpeg_data JPEG image data
     * @param jpeg_size Size of JPEG data in bytes
     * @param filename Filename for the uploaded image (e.g., "MAC_timestamp.jpg")
     * @param url_out Buffer to store the resulting S3 URL (optional)
     * @param url_size Size of url_out buffer
     * @return esp_err_t ESP_OK on success
     */
    esp_err_t upload_image(
        const uint8_t* jpeg_data,
        size_t jpeg_size,
        const char* filename,
        char* url_out = nullptr,
        size_t url_size = 0
    );

private:
    /**
     * @brief Generate AWS Signature V4 for authentication
     */
    esp_err_t generate_s3_signature(const char* method, const char* uri,
                                    char* signature_out, size_t sig_size);
    
    /**
     * @brief Build S3 URL for the uploaded file
     */
    void build_s3_url(const char* filename, char* url_out, size_t url_size);
    
    char m_bucket_name[64];
    char m_region[32];
    char m_access_key[128];
    char m_secret_key[128];
    bool m_use_presigned_urls;
};

} // namespace contagem
