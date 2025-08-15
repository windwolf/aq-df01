#ifndef SHARED_HPP
#define SHARED_HPP

#pragma once

#include "base.hpp"

struct ReportedState {
  uint8_t  status;
  uint8_t  speedLevel;       // 0: 30mm/min, 1: 100mm/min
  uint16_t targetPressure;   // KG
  uint16_t currentPressure;  // KG
  uint16_t errorCode;
};

enum class AppMode {
  kIdle = 0,
  kSetting,
  kRunning,
  kReleasing,
  kError,
};

enum class AppDisplayMode {
  kCurrent = 0,
  kTarget,
};

struct AppState {
  ReportedState deviceStatus;

  AppMode        currentMode        = AppMode::kIdle;
  AppDisplayMode currentDisplayMode = AppDisplayMode::kCurrent;

  uint16_t targetPressure   = 0;  // Target pressure in kg
  uint16_t targetSpeedLevel = 0;  // Speed level: 0: 30mm/min, 1: 100mm/min

  uint8_t settingGrid       = 0;  // 0-4
  int16_t settingPressure   = 0;  // Current setting pressure in kg
  uint8_t settingSpeedLevel = 0;  // Current setting speed level: 0: 30mm/min, 1: 100mm/min
};

constexpr static const uint8_t kFramePrefix = 0x55;

// 以下是电驱拉力器的工作状态.

// constexpr static const uint8_t kAppStateIniting = 0x00;
// constexpr static const uint8_t kAppStateReady   = 0x10;
// constexpr static const uint8_t kAppStateRunning = 0x20;
// constexpr static const uint8_t kAppStateError   = 0xFF;

constexpr static const uint8_t kExecutorStateReady = 0x10;  // Maybe not necessary, servo driver will do the same thing.

constexpr static const uint8_t kExecutorStateRunning        = 0x20;
constexpr static const uint8_t kExecutorStateRunningFree    = 0x24;  // Free running state, not used in this project.
constexpr static const uint8_t kExecutorStateRunningPress   = 0x21;  // Pressing pressure.
constexpr static const uint8_t kExecutorStateRunningHold    = 0x22;  // Holding pressure.
constexpr static const uint8_t kExecutorStateRunningRelease = 0x23;  // Releasing pressure.

constexpr static const uint8_t kExecutorStateReturning = 0x31;  // Returning to origin.
constexpr static const uint8_t kExecutorStateError     = 0xFF;

constexpr static const uint8_t kCommandNone       = 0x00;  // only used in inner logic.
constexpr static const uint8_t kCommandStart      = 0x01;  // Start the system.
constexpr static const uint8_t kCommandStop       = 0x02;  // Stop the system.
constexpr static const uint8_t kCommandRelease    = 0x03;  // Release the system.
constexpr static const uint8_t kReturnToZero      = 0x04;  // Return to zero position.
constexpr static const uint8_t kCommandDown       = 0x06;  // Set target pressure.
constexpr static const uint8_t kCommandUp         = 0x07;  // Set target pressure.
constexpr static const uint8_t kCommandClearAlarm = 0x11;  // Clear alert status.
constexpr static const uint8_t kCommandCalibrate  = 0x0E;  // Calibrate the system.

constexpr static const uint8_t kCommandSetPid = 0x05;  // Set PID parameters.

constexpr static const uint8_t kReportStatus = 0x20;  // Set target pressure.

constexpr static const uint8_t kErrorCodeNoError      = 0x00;
constexpr static const uint8_t kErrorCodeServeOffline = 0x01;  // Service is offline.
constexpr static const uint8_t kErrorCodeServeError   = 0x02;  //
constexpr static const uint8_t kErrorCodeOverPressure = 0x11;  // Over pressure detected.
constexpr static const uint8_t kErrorUnknownCommand   = 0x31;  // Over voltage detected.

constexpr static const char* ExecutorStatusToString(uint8_t status) {
  switch (status) {
    case kExecutorStateReady:
      return "Ready";
    case kExecutorStateRunning:
      return "Running";
    case kExecutorStateRunningFree:
      return "Running Free";
    case kExecutorStateRunningPress:
      return "Running Press";
    case kExecutorStateRunningHold:
      return "Running Hold";
    case kExecutorStateRunningRelease:
      return "Running Release";
    case kExecutorStateReturning:
      return "Returning to Origin";
    case kExecutorStateError:
      return "Error";
    default:
      return "Unknown";
  }
}

constexpr static const char* SpeedLevelToString(uint8_t sppeedLevel) {
  switch (sppeedLevel) {
    case 0:
      return "Slow";
    case 1:
      return "Fast";

    default:
      return "Unknown";
  }
}

#endif  //SHARED_HPP