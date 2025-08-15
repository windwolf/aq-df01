#ifndef ___CONSTANTS_H__
#define ___CONSTANTS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "config.h"

// constexpr static const uint16_t ConvertKgToRawValue(uint16_t kgValue) {
//     return (uint32_t)(((float)kgValue * (PRESS_MAX_CURR_MA - PRESS_ZERO_CURR_MA) / PRESS_MAX_SCALE_KG + PRESS_ZERO_CURR_MA) * R_PRESS_OHM * 4095 / 1000 / 3.3);
// }

// constexpr static const uint16_t ConvertRawValueToKg(uint16_t rawValue) {
//     return (uint32_t)(((float)rawValue * 3.3 / R_PRESS_OHM * 1000 / (PRESS_MAX_CURR_MA - PRESS_ZERO_CURR_MA)) * PRESS_MAX_SCALE_KG / 4095);
// }

constexpr static const float KG_TO_RAW_FACTOR =
    (PRESS_MAX_CURR_MA - PRESS_ZERO_CURR_MA) / (float)(PRESS_MAX_SCALE_KG)*R_PRESS_OHM * 4095 / 3.3f / 1000;

constexpr static const uint16_t ConvertKgToRawValue(uint16_t kg) {
    return (uint16_t)(kg * KG_TO_RAW_FACTOR);
}

constexpr static const uint16_t ConvertRawValueToKg(uint16_t rawValue) {
    return (uint16_t)(rawValue / KG_TO_RAW_FACTOR);
}

constexpr static const uint16_t ConvertRpmValueToFreq(uint16_t rpm) {
    return rpm * SERVO_RPM_TO_FREQ_FACTOR;
}

constexpr static const uint16_t FAST_MODE_MAX_FREQ = ConvertRpmValueToFreq(FAST_MODE_MAX_SPEED_DPM);  // 100mm/min
constexpr static const uint16_t SLOW_MODE_MAX_FREQ = ConvertRpmValueToFreq(SLOW_MODE_MAX_SPEED_DPM);  // 30mm/min

// constexpr static const uint16_t PRESS_HOLD_THRESHOLD_RAW = ConvertKgToRawValue(PRESS_HOLD_THRESHOLD_KG);
constexpr static const uint16_t PRESS_MAX_SCALE_RAW = ConvertKgToRawValue(PRESS_MAX_SCALE_KG);
#ifdef __cplusplus
}
#endif

#endif  // ___CONSTANTS_H__
