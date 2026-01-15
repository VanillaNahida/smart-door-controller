#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "network/wifi_manager.h"
#include "network/web_config.h"
#include "hardware/uart_manager.h"

// 任务优先级定义
extern const UBaseType_t WIFI_TASK_PRIORITY;
extern const UBaseType_t WEB_SERVER_TASK_PRIORITY;
extern const UBaseType_t MAIN_TASK_PRIORITY;

extern const UBaseType_t TASK_STACK_SIZE;

// 任务句柄
extern TaskHandle_t wifiTaskHandle;
extern TaskHandle_t webServerTaskHandle;
extern TaskHandle_t mainTaskHandle;

// 任务管理类
class TaskManager {
public:
  TaskManager(WiFiManager& wifiManager, WebConfig& webConfig, UARTManager& uartManager);
  ~TaskManager();
  
  // 初始化所有任务
  void initializeTasks();
  
  // 启动所有任务
  void startAllTasks();
  
  // 停止所有任务
  void stopAllTasks();
  
  // WiFi连接状态标志
  bool isWiFiConnected();
  void setWiFiConnected(bool connected);
  
  // 配网模式标志
  bool isConfigMode();
  void setConfigMode(bool configMode);
  
  // 尝试连接已保存的WiFi网络
  bool connectToSavedWiFi();
  
private:
  WiFiManager& wifiManager;      // 引用WiFi管理器
  WebConfig& webConfig;         // 引用Web配置器
  UARTManager& uartManager;     // 引用UART管理器
  
  bool wifiConnected;           // WiFi连接状态
  bool configMode;              // 配网模式标志
  
  // WiFi管理任务
  static void wifiTask(void* pvParameters);
  
  // Web服务器任务
  static void webServerTask(void* pvParameters);
  
  // 主任务
  static void mainTask(void* pvParameters);
};

#endif // TASK_MANAGER_H