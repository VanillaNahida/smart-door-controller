#include "gpio.h"
#include <ArduinoLog.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "hardware/uart_manager.h"

GPIOManager::GPIOManager() : uartManager(NULL), actionActive(false),
                             actionPin(0), actionRestoreState(false), actionEndTime(0) {
}

GPIOManager::~GPIOManager() {
}

void GPIOManager::setUARTManager(UARTManager* uartManager) {
  this->uartManager = uartManager;
  Log.notice("[gpio] UART管理器已设置\n");
}

void GPIOManager::initialize() {
  // 初始化所有GPIO引脚
  setupPin(GPIO_ACTION_ON_PIN);
  setupPin(GPIO_ACTION_OFF_PIN);
  setupPin(GPIO_ACTION_STOP_PIN);
  setupPin(GPIO_ACTION_LOCK_PIN);
  
  Log.notice("[gpio] GPIO初始化完成\n");
}

void GPIOManager::setupPin(uint8_t pin) {
  // 设置引脚为输出模式
  pinMode(pin, OUTPUT);
  // 初始状态为低电平
  digitalWrite(pin, LOW);
}

void GPIOManager::executeAction(const char* action) {
  Log.notice("[gpio] 执行动作: %s\n", action);
  
  // 根据动作类型播放语音并控制相应的GPIO引脚
  if (strcmp(action, "on") == 0) {
    // 播放已发送开门指令语音
    if (uartManager) {
      uartManager->playDoorOpenCommandSent();
      Log.notice("[gpio] 播放开门指令语音\n");
    }
    controlPin(GPIO_ACTION_ON_PIN, HIGH, GPIO_ACTION_DURATION);
  } else if (strcmp(action, "off") == 0) {
    // 播放已发送关门指令语音
    if (uartManager) {
      uartManager->playDoorCloseCommandSent();
      Log.notice("[gpio] 播放关门指令语音\n");
    }
    controlPin(GPIO_ACTION_OFF_PIN, HIGH, GPIO_ACTION_DURATION);
  } else if (strcmp(action, "stop") == 0) {
    // 播放已发送停止指令语音
    if (uartManager) {
      uartManager->playDoorStopCommandSent();
      Log.notice("[gpio] 播放停止指令语音\n");
    }
    controlPin(GPIO_ACTION_STOP_PIN, HIGH, GPIO_ACTION_DURATION);
  } else if (strcmp(action, "lock") == 0) {
    // 播放已发送锁门指令语音
    if (uartManager) {
      uartManager->playDoorLockCommandSent();
      Log.notice("[gpio] 播放锁门指令语音\n");
    }
    controlPin(GPIO_ACTION_LOCK_PIN, HIGH, GPIO_ACTION_DURATION);
  } else {
    Log.error("[gpio] 未知动作: %s\n", action);
  }
}

void GPIOManager::controlPin(uint8_t pin, bool state, unsigned long duration) {
  // 设置引脚状态
  digitalWrite(pin, state);
  Log.notice("[gpio] 控制引脚 %d: %s\n", pin, state ? "HIGH" : "LOW");

  // 记录复位计划，由loop()在duration结束时将引脚恢复，避免阻塞任务
  if (duration > 0) {
    actionActive = true;
    actionPin = pin;
    actionRestoreState = !state;
    actionEndTime = millis() + duration;
  }
}

void GPIOManager::loop() {
  if (actionActive && millis() >= actionEndTime) {
    actionActive = false;
    digitalWrite(actionPin, actionRestoreState);
    Log.notice("[gpio] 引脚 %d 已恢复: %s\n", actionPin, actionRestoreState ? "HIGH" : "LOW");
  }
}
