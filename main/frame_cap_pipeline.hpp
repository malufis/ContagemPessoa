#pragma once
#include "who_frame_cap.hpp"

// Frame capture pipeline for ESP32-S3 with DVP camera
// Optimized for pedestrian detection (224x224 input)
namespace contagem {

#if CONFIG_IDF_TARGET_ESP32S3
/**
 * @brief Get frame capture pipeline with LCD display support
 * @return Configured WhoFrameCap pipeline
 */
who::frame_cap::WhoFrameCap *get_dvp_frame_cap_pipeline();

/**
 * @brief Get frame capture pipeline without LCD (Terminal mode)
 * @return Configured WhoFrameCap pipeline
 */
who::frame_cap::WhoFrameCap *get_term_dvp_frame_cap_pipeline();
#endif

} // namespace contagem
