#include <Arduino.h>
#include <ArduinoLog.h>
#include <PubSubClient.h>
#include "network/wifi_manager.h"
#include "network/web_config.h"
#include "core/task_manager.h"
#include "hardware/uart_manager.h"
#include "display/oled.h"
#include "config/config.h"
#include "config/settings.h"

// 创建全局对象
WiFiManager wifiManager;
UARTManager uartManager;
WebConfig webConfig(wifiManager, uartManager);
TaskManager taskManager(wifiManager, webConfig, uartManager);

void setup() {
  // 初始化串口通信
  Serial.begin(115200);
  delay(1000); // 等待串口初始化完成
  
  // 初始化ArduinoLog库
  Log.begin(LOG_LEVEL_NOTICE, &Serial);
  
  // 初始化UART管理器用于控制语音模块
  uartManager.initialize();
  
  // 加载NVS设备配置（夜间静音、启动静音等），须在播放语音前完成
  SettingsManager::getInstance().begin();
  
  // 初始化OLED显示屏（开机即显示版本号）
  OLEDManager::getInstance().begin();
  
  Log.notice("[main] 智能门锁控制器启动中...\n");
  Log.notice("[main] Firmware Version: %s Powered By FreeRTOS\n", FIRMWARE_VERSION);
  Log.notice("[main] 本项目由虚空终端 Akasha Terminal 强力驱动~\n");
  
  // 播放欢迎语音
  uartManager.playWelcome();

  // 在FreeRTOS中，在任务中应使用vTaskDelay而非delay函数
  // 但在setup()函数这种非任务上下文中，可以继续使用delay
  // 如果需要在FreeRTOS任务中增加延时，应使用以下方式：
  // vTaskDelay(pdMS_TO_TICKS(延时毫秒数));
  // 播放欢迎语音期间持续驱动OLED启动动画（作者→版本号→正在初始化），
  // 否则主任务尚未启动，3秒的启动画面会被跳过
  unsigned long bootStart = millis();
  while (millis() - bootStart < 6500) {
    OLEDManager::getInstance().update();
    delay(25); // 与OLED渲染帧间隔一致，驱动滚动动画
  }

  // 初始化并启动所有任务
  taskManager.initializeTasks();
}

void loop() {
  // 由于使用FreeRTOS任务管理，主循环可以留空
  // 所有功能由各个任务处理
  vTaskDelay(pdMS_TO_TICKS(1000)); // 避免循环过快占用过多资源
}