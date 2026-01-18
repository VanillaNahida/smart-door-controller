#ifndef TASK_MANAGER_H
#define TASK_MANAGER_H

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "network/wifi_manager.h"
#include "network/web_config.h"
#include "network/mqtt.h"
#include "hardware/uart_manager.h"
#include "hardware/gpio.h"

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
  MQTTManager* mqttManager;     // MQTT管理器指针
  WiFiClient wifiClient;         // WiFi客户端，用于MQTT连接
  GPIOManager* gpioManager;      // GPIO管理器指针
  
  bool wifiConnected;           // WiFi连接状态
  bool configMode;              // 配网模式标志
  bool mqttConnected;           // MQTT连接状态
  
  // WiFi管理任务
  static void wifiTask(void* pvParameters);
  
  // Web服务器任务
  static void webServerTask(void* pvParameters);
  
  // 主任务
  static void mainTask(void* pvParameters);
  
  // MQTT回调函数
  static void mqttConnectionCallback(bool connected, const char* reason);
  static void mqttMessageCallback(const char* topic, const byte* payload, unsigned int length);
  
  // 解析MQTT消息中的action字段
  static bool parseMqttAction(const char* message, char* action, size_t actionSize);
};

#endif // TASK_MANAGER_H