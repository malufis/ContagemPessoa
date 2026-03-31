#include "frame_cap_pipeline.hpp"
#include "who_cam.hpp"
#include "who_dfr1154_cam.hpp"
#include "board_dfr1154.h"

using namespace who::cam;
using namespace who::frame_cap;

namespace contagem {

// Pedestrian detection model parameters
// Model takes 3 frames to process and expects 224x224 input
#define MODEL_TIME 3
#define MODEL_INPUT_W 224
#define MODEL_INPUT_H 224

#if CONFIG_IDF_TARGET_ESP32S3

WhoFrameCap *get_dvp_frame_cap_pipeline()
{
    // Frame buffer count: MODEL_TIME + 3
    // This ensures enough buffers for:
    // - 3 frames for model processing time
    // - 1 frame being captured
    // - 1 frame in display queue
    // - 1 frame being processed
    // Using QVGA (320x240) to match AI model and eliminate hal mismatch
    framesize_t frame_size = FRAMESIZE_QVGA;
    
    WhoCam *cam = nullptr;

#if CONFIG_BOARD_DFR1154
    cam = new WhoDFR1154Cam(PIXFORMAT_RGB565, frame_size, 15);
#elif defined(BSP_BOARD_ESP32_S3_KORVO_2)
    cam = new WhoS3Cam(PIXFORMAT_RGB565, frame_size, 15, true, true);
#else
    cam = new WhoS3Cam(PIXFORMAT_RGB565, frame_size, 15);
#endif
    
    auto frame_cap = new WhoFrameCap();
    frame_cap->add_node<WhoFetchNode>("FrameCapFetch", cam);
    
    return frame_cap;
}

WhoFrameCap *get_term_dvp_frame_cap_pipeline()
{
    // Using QVGA (320x240) to match AI model and eliminate hal mismatch
    framesize_t frame_size = FRAMESIZE_QVGA;
    
    WhoCam *cam = nullptr;

#if CONFIG_BOARD_DFR1154
    cam = new WhoDFR1154Cam(PIXFORMAT_RGB565, frame_size, MODEL_TIME + 2);
#elif defined(BSP_BOARD_ESP32_S3_KORVO_2)
    cam = new WhoS3Cam(PIXFORMAT_RGB565, frame_size, MODEL_TIME + 2, true, true);
#else
    cam = new WhoS3Cam(PIXFORMAT_RGB565, frame_size, MODEL_TIME + 2);
#endif
    
    auto frame_cap = new WhoFrameCap();
    frame_cap->add_node<WhoFetchNode>("FrameCapFetch", cam);
    
    return frame_cap;
}

#endif // CONFIG_IDF_TARGET_ESP32S3

} // namespace contagem
