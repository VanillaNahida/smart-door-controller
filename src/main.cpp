#include <Arduino.h>
#include "wifi_manager.h"
#include "web_config.h"
#include "task_manager.h"
#include "uart_manager.h"

// 创建全局对象
WiFiManager wifiManager;
UARTManager uartManager;
WebConfig webConfig(wifiManager, uartManager);
TaskManager taskManager(wifiManager, webConfig, uartManager);

void setup() {
  // 初始化串口通信
  Serial.begin(115200);
  delay(1000); // 等待串口初始化完成
  
  // 初始化UART管理器用于控制语音模块
  uartManager.initialize();
  
  Serial.println("智能门锁控制器启动中...");
  Serial.println("版本: 1.0.0 (FreeRTOS任务管理)");
  
  // 播放欢迎语音
  uartManager.playWelcome();
  
  // 初始化并启动所有任务
  taskManager.initializeTasks();
  
  Serial.println("系统初始化完成，所有任务已启动");
}

void loop() {
  // 由于使用FreeRTOS任务管理，主循环可以留空
  // 所有功能由各个任务处理
  vTaskDelay(pdMS_TO_TICKS(1000)); // 避免循环过快占用过多资源
}