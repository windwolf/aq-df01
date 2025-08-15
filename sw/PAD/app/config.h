#ifndef ___CONFIG_H__
#define ___CONFIG_H__

#include "type.hpp"

#ifdef __cplusplus
extern "C" {
#endif

#define APP_NAME    "AQ-DF01-PAD"
#define APP_VERSION "1.0"

#undef ENABLE_TEST_MODE
// #define ENABLE_TEST_MODE

// Servo driver parameters
constexpr static const uint16_t SERVO_MAX_SPEED = 100;  // 100mm/rev is the max speed of the servo motor.

constexpr static const int16_t FAST_MODE_MAX_SPEED_DPM = 100;  // 25kHz=150rpm=100mm/min
constexpr static const int16_t SLOW_MODE_MAX_SPEED_DPM = 30;   // 7.5kHz=45rpm=30mm/min

// Pressure sensor parameters
constexpr static const uint16_t PRESS_HOLD_THRESHOLD_KG  = 5;   // 5kg
constexpr static const uint16_t FREE_RUNING_THRESHOLD_KG = 10;  // 5kg

constexpr static const uint32_t PRESS_ADC_CALIBRATE_SAMPLING_COUNT = 100;

// Executor parameters

// pid input: pressure in KG 0-2000, in raw value 0-2978
// pid output: speed in Hz -25000 ~ 25000 on fast mode, -7500 ~ 7500 on slow mode
// pid sample time: 2ms

constexpr static const float PID_SAMPLE_TIME               = 0.002f;    // PID sample time in seconds
constexpr static const float PID_KP_FAST                   = 4.0f;      // Proportional gain
constexpr static const float PID_KI_FAST                   = 0.5f;      // Integral gain
constexpr static const float PID_KD_FAST                   = 0.00f;     // Derivative gain
constexpr static const float PID_TAU_FAST                  = 0.0f;      // Derivative filter time constant
constexpr static const float PID_INTEGRATOR_LIMIT_MAX_FAST = 5000.0f;   //
constexpr static const float PID_INTEGRATOR_LIMIT_MIN_FAST = -5000.0f;  // Maximum integrator limit

constexpr static const float PID_KP_SLOW                   = 3.0f;      // Proportional gain
constexpr static const float PID_KI_SLOW                   = 0.5f;      // Integral gain
constexpr static const float PID_KD_SLOW                   = 0.00f;     // Derivative gain
constexpr static const float PID_TAU_SLOW                  = 0.0f;      // Derivative filter time constant
constexpr static const float PID_INTEGRATOR_LIMIT_MAX_SLOW = 3000.0f;   //
constexpr static const float PID_INTEGRATOR_LIMIT_MIN_SLOW = -3000.0f;  // Maximum integrator limit

// Hardware profile
constexpr static const uint32_t R_PRESS_OHM        = 150;   // ohm.
constexpr static const uint32_t PRESS_ZERO_CURR_MA = 4;     // 4mA is the zero current.
constexpr static const uint32_t PRESS_MAX_CURR_MA  = 20;    // 20mA is the max current.
constexpr static const int16_t  PRESS_MAX_SCALE_KG = 2000;  // 2000kg is the max scale.

constexpr static const int32_t  PULSE_PER_REVOLUTION = 10000;  // 10000 pulses per revolution
constexpr static const int32_t  REDUCTION_RATIO      = 15;     // 15:1 reduction  ratio
constexpr static const uint16_t LEAD_SCREW_PITCH     = 10;     // 10mm lead screw pitch

// 15(减速比) / 10(螺杆导程mm/rev) * 10000(单圈脉冲) / 60
constexpr static const uint16_t SERVO_RPM_TO_FREQ_FACTOR =
  PULSE_PER_REVOLUTION * REDUCTION_RATIO / LEAD_SCREW_PITCH / 60;  // Factor to convert RPM to frequency in Hz

constexpr static const uint16_t TIM1_COUNTER_FREQ = 50000;  // 50kHz

#ifdef __cplusplus
}
#endif

#endif  // ___CONFIG_H__
