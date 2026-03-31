#include "who_dfr1154_cam.hpp"
#include "esp_err.h"
#include "esp_log.h"

static const char *TAG = "WhoDFR1154Cam";

namespace who {
namespace cam {

WhoDFR1154Cam::WhoDFR1154Cam(const pixformat_t pixel_format,
                             const framesize_t frame_size,
                             const uint8_t fb_count,
                             bool vertical_flip,
                             bool horizontal_flip) :
    WhoCam(fb_count, resolution[frame_size].width, resolution[frame_size].height), m_format(pixel_format)
{
    camera_config_t camera_config = DFR1154_CAMERA_CONFIG;
    camera_config.pixel_format = pixel_format;
    camera_config.frame_size = frame_size;
    camera_config.fb_count = fb_count;
    
    // Ensure I2C is initialized if not using generic BSP
    // DFRobot uses internal I2C for camera
    
    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed with error 0x%x", err);
        return;
    }

    sensor_t *s = esp_camera_sensor_get();
    // DFR1154 OV3660 might need specific orientation
    s->set_vflip(s, vertical_flip ? 1 : 0);
    s->set_hmirror(s, horizontal_flip ? 1 : 0);
    
    ESP_LOGI(TAG, "DFR1154 Camera initialized successfully");
}

WhoDFR1154Cam::~WhoDFR1154Cam()
{
    esp_camera_deinit();
}

cam_fb_t *WhoDFR1154Cam::cam_fb_get()
{
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb) {
        return NULL;
    }
    int i = get_cam_fb_index();
    m_cam_fbs[i] = cam_fb_t(*fb);
    return &m_cam_fbs[i];
}

void WhoDFR1154Cam::cam_fb_return(cam_fb_t *fb)
{
    esp_camera_fb_return((camera_fb_t *)fb->ret);
}

int WhoDFR1154Cam::get_cam_fb_index()
{
    static int i = 0;
    int index = i;
    i = (i + 1) % m_fb_count;
    return index;
}

} // namespace cam
} // namespace who
