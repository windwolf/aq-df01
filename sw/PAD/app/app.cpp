#include "config.h"
#include "main.h"
#include "stm32g4xx_hal.h"

#include "usart.h"

#include "app-framework.hpp"
#include "Executor.hpp"
#include "CommandTx.hpp"
#include "StateRx.hpp"

#include "logger.hpp"
#include "Display.hpp"
LOGGER("app")

using namespace wibot;

Uart cmdUart(&huart1, "cmdUart", true);          // UART for command reception
Uart displayUart(&huart2, "displayUart", true);  // UART for display communication

CommandTx commandTx(cmdUart);
StateRx   stateRx(cmdUart);

Executor executor(commandTx, stateRx);

Display display(displayUart, executor);  // Display thread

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
    stateRx.start();
    Thread::sleep(100);
    display.start();
    Thread::sleep(100);
    commandTx.start();
    Thread::sleep(100);
    executor.start();
  }

 private:
  uint8_t _stackBuf[1024] = {0};  // Stack buffer for the thread
};

App app;
