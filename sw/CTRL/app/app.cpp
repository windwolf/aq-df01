#include "config.h"
#include "main.h"
#include "stm32g4xx_hal.h"

#include "app-framework.hpp"
#include "PressureSensor.hpp"
#include "ServoDriver.hpp"
#include "Executor.hpp"
#include "CommandRx.hpp"
#include "StateTx.hpp"

#include "logger.hpp"
LOGGER("app")

using namespace wibot;

Uart btUart(&huart2, "bt_cmd", true);    // UART for command reception
Uart padUart(&huart3, "pad_cmd", true);  // UART for pad commands

PressureSensor pressureSensor;
ServoDriver    servoDriver;

Executor  executor(pressureSensor, servoDriver);
CommandRx btCommandRx(btUart, executor, true);
StateTx   btStateTx(btUart, executor, pressureSensor);
CommandRx padCommandRx(padUart, executor, false);
StateTx   padStateTx(padUart, executor, pressureSensor);

class App : public AppFramework, public Thread {
 public:
  App() : AppFramework(APP_NAME, APP_VERSION), Thread("App", Buffer(_stackBuf, sizeof(_stackBuf)), 3, false) {
  }
  void onRun() override {
    this->start();
  }

 protected:
  void run() override {
    Thread::sleep(500);
    pressureSensor.start();  // Start the pressure sensor, and calibrate the zero offset.
    btStateTx.setup();       // Setup the StateTx thread, including initializing Bluetooth AT commands.
    servoDriver.startup();   // Start the servo driver, enabling PWM and outputs.

#ifdef ENABLE_TEST_MODE

    servoDriver.enable(false);
    servoDriver.setSpeed(0);
    Thread::sleep(500);        // Wait for servo to stop
    servoDriver.enable(true);  // Enable the servo driver for testing
    servoDriver.setSpeed(25000);
    Thread::sleep(1000);  // Wait for servo to move
    servoDriver.setSpeed(0);
    Thread::sleep(500);  // Wait for servo to move back
    servoDriver.setSpeed(-25000);
    Thread::sleep(1000);  // Wait for servo to move back
    servoDriver.setSpeed(0);
    servoDriver.enable(false);  // Disable the servo driver after testing

#endif  // ENABLE_TEST_MODE

    executor.start();

    btStateTx.start();
    padStateTx.start();
    btCommandRx.start();
    padCommandRx.start();
  }

 private:
  uint8_t _stackBuf[1024] = {0};  // Stack buffer for the thread
};

App app;
