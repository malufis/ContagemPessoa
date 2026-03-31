#include "s3_uploader.hpp"
#include "config.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "mbedtls/md.h"
#include "mbedtls/sha256.h"
#include <string.h>
#include <time.h>
#include <algorithm>

static const char *TAG = "S3Upl";

namespace contagem {

// HMAC-SHA256 Helper
static void hmac_sha256(const uint8_t *key, size_t key_len, const uint8_t *data, size_t data_len, uint8_t *digest) {
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1);
    mbedtls_md_hmac_starts(&ctx, key, key_len);
    mbedtls_md_hmac_update(&ctx, data, data_len);
    mbedtls_md_hmac_finish(&ctx, digest);
    mbedtls_md_free(&ctx);
}

// SHA256 Helper
static void sha256_hash(const uint8_t *data, size_t data_len, char *hex_output) {
    uint8_t digest[32];
    mbedtls_sha256(data, data_len, digest, 0);
    for (int i = 0; i < 32; i++) {
        sprintf(hex_output + (i * 2), "%02x", digest[i]);
    }
    hex_output[64] = 0;
}

S3Uploader::S3Uploader() : m_use_presigned_urls(false) {
    memset(m_bucket_name, 0, sizeof(m_bucket_name));
    memset(m_region, 0, sizeof(m_region));
    memset(m_access_key, 0, sizeof(m_access_key));
    memset(m_secret_key, 0, sizeof(m_secret_key));
}

S3Uploader::~S3Uploader() {}

esp_err_t S3Uploader::init(const char* bucket_name, const char* region,
                          const char* access_key, const char* secret_key) {
    if (!bucket_name || !region) return ESP_ERR_INVALID_ARG;
    strncpy(m_bucket_name, bucket_name, sizeof(m_bucket_name) - 1);
    strncpy(m_region, region, sizeof(m_region) - 1);
    if (access_key && secret_key && strlen(access_key) > 0) {
        strncpy(m_access_key, access_key, sizeof(m_access_key) - 1);
        strncpy(m_secret_key, secret_key, sizeof(m_secret_key) - 1);
        m_use_presigned_urls = false;
    } else {
        m_use_presigned_urls = true;
    }
    return ESP_OK;
}

esp_err_t S3Uploader::upload_image(const uint8_t* jpeg_data, size_t jpeg_size, const char* filename, char* url_out, size_t url_size) {
    if (!jpeg_data || jpeg_size == 0 || !filename) return ESP_ERR_INVALID_ARG;

    // Se as chaves não estiverem configuradas, pulamos o upload
    if (strlen(m_access_key) == 0 || strlen(m_bucket_name) == 0) {
        ESP_LOGW(TAG, "S3 Upload ignorado: chaves AWS ou Bucket não configurados.");
        return ESP_OK;
    }

    // 1. Prepare Host and URL
    char host[128];
    char endpoint[256];
    snprintf(host, sizeof(host), "%s.s3.%s.amazonaws.com", m_bucket_name, m_region);
    snprintf(endpoint, sizeof(endpoint), "https://%s/%s", host, filename);

    // 2. Dates
    time_t now;
    time(&now);
    struct tm timeinfo;
    gmtime_r(&now, &timeinfo);
    char amz_date[17]; // YYYYMMDDTHHMMSSZ
    char datestamp[9]; // YYYYMMDD
    strftime(amz_date, sizeof(amz_date), "%Y%m%dT%H%M%SZ", &timeinfo);
    strftime(datestamp, sizeof(datestamp), "%Y%m%d", &timeinfo);

    // 3. Hashes
    char payload_hash[65];
    sha256_hash(jpeg_data, jpeg_size, payload_hash);

    // 4. Canonical Request
    char canonical_req[1024];
    snprintf(canonical_req, sizeof(canonical_req),
             "PUT\n/%s\n\nhost:%s\nx-amz-content-sha256:%s\nx-amz-date:%s\n\nhost;x-amz-content-sha256;x-amz-date\n%s",
             filename, host, payload_hash, amz_date, payload_hash);
    
    char canonical_req_hash[65];
    sha256_hash((uint8_t*)canonical_req, strlen(canonical_req), canonical_req_hash);

    // 5. String to Sign
    char string_to_sign[256];
    snprintf(string_to_sign, sizeof(string_to_sign),
             "AWS4-HMAC-SHA256\n%s\n%s/%s/s3/aws4_request\n%s",
             amz_date, datestamp, m_region, canonical_req_hash);

    // 6. Signature
    uint8_t k_date[32], k_region[32], k_service[32], k_signing[32];
    char k_secret_prefixed[134];
    snprintf(k_secret_prefixed, sizeof(k_secret_prefixed), "AWS4%s", m_secret_key);
    
    hmac_sha256((uint8_t*)k_secret_prefixed, strlen(k_secret_prefixed), (uint8_t*)datestamp, 8, k_date);
    hmac_sha256(k_date, 32, (uint8_t*)m_region, strlen(m_region), k_region);
    hmac_sha256(k_region, 32, (uint8_t*)"s3", 2, k_service);
    hmac_sha256(k_service, 32, (uint8_t*)"aws4_request", 12, k_signing);

    uint8_t signature[32];
    hmac_sha256(k_signing, 32, (uint8_t*)string_to_sign, strlen(string_to_sign), signature);
    
    // DEBUG: Show Canonical Request and String to Sign
    ESP_LOGI(TAG, "--- SIGNATURE DEBUG ---");
    ESP_LOGI(TAG, "Canonical Request:\n%s", canonical_req);
    ESP_LOGI(TAG, "String to Sign:\n%s", string_to_sign);
    
    char signature_hex[65];
    for (int i = 0; i < 32; i++) sprintf(signature_hex + (i * 2), "%02x", signature[i]);
    signature_hex[64] = 0;

    // 7. HTTP Auth Header
    char auth_header[1024];
    snprintf(auth_header, sizeof(auth_header),
             "AWS4-HMAC-SHA256 Credential=%s/%s/%s/s3/aws4_request, SignedHeaders=host;x-amz-content-sha256;x-amz-date, Signature=%s",
             m_access_key, datestamp, m_region, signature_hex);

    // 8. Execute HTTP PUT
    esp_http_client_config_t config = {};
    config.url = endpoint;
    config.method = HTTP_METHOD_PUT;
    config.timeout_ms = 15000;      // 15 seconds
    config.buffer_size = 4096;      // Large buffer for S3/AWS Certs
    config.buffer_size_tx = 1024;
    config.max_redirection_count = 5;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    
    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "Host", host);
    esp_http_client_set_header(client, "x-amz-date", amz_date);
    esp_http_client_set_header(client, "x-amz-content-sha256", payload_hash);
    esp_http_client_set_header(client, "Authorization", auth_header);
    esp_http_client_set_header(client, "Content-Type", "image/jpeg");
    
    // ATTACH DATA
    esp_http_client_set_post_field(client, (const char*)jpeg_data, jpeg_size);
    
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        if (status >= 200 && status < 300) {
            ESP_LOGI(TAG, "S3 Upload Success: %d", status);
            if (url_out) strncpy(url_out, endpoint, url_size);
        } else {
            ESP_LOGE(TAG, "S3 Upload Error Status: %d", status);
            // Read response body (S3 sends XML error)
            char error_buf[512];
            int read = esp_http_client_read_response(client, error_buf, sizeof(error_buf) - 1);
            if (read > 0) {
                error_buf[read] = 0;
                ESP_LOGE(TAG, "S3 Error Response: %s", error_buf);
            }
            err = ESP_FAIL;
        }
    } else {
        ESP_LOGE(TAG, "HTTP perform failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return err;
}

void S3Uploader::build_s3_url(const char* filename, char* url_out, size_t url_size) {
    snprintf(url_out, url_size, "https://%s.s3.%s.amazonaws.com/%s", m_bucket_name, m_region, filename);
}

} // namespace contagem
