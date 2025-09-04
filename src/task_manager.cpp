#include "task_manager.h"

// 任务优先级定义
const UBaseType_t WIFI_TASK_PRIORITY = 2;
const UBaseType_t WEB_SERVER_TASK_PRIORITY = 1;
const UBaseType_t MAIN_TASK_PRIORITY = 3;

const UBaseType_t TASK_STACK_SIZE = 4096;

// 任务句柄
TaskHandle_t wifiTaskHandle = NULL;
TaskHandle_t webServerTaskHandle = NULL;
TaskHandle_t mainTaskHandle = NULL;

TaskManager::TaskManager(WiFiManager& wifiManager, WebConfig& webConfig, UARTManager& uartManager)
  : wifiManager(wifiManager), webConfig(webConfig), uartManager(uartManager),
    wifiConnected(false), configMode(false) {
}

TaskManager::~TaskManager() {
  // 析构函数，停止所有任务
  stopAllTasks();
}

void TaskManager::initializeTasks() {
  // 创建所有任务
  xTaskCreate(
    wifiTask,
    "WiFi Task",
    TASK_STACK_SIZE,
    this,
    WIFI_TASK_PRIORITY,
    &wifiTaskHandle
  );
  
  xTaskCreate(
    webServerTask,
    "Web Server Task",
    TASK_STACK_SIZE,
    this,
    WEB_SERVER_TASK_PRIORITY,
    &webServerTaskHandle
  );
  
  xTaskCreate(
    mainTask,
    "Main Task",
    TASK_STACK_SIZE,
    this,
    MAIN_TASK_PRIORITY,
    &mainTaskHandle
  );
  
  Serial.println("所有任务初始化完成");
}

void TaskManager::startAllTasks() {
  // 任务已经在initializeTasks中创建并启动
  Serial.println("所有任务已启动");
}

void TaskManager::stopAllTasks() {
  // 删除所有任务
  if (wifiTaskHandle != NULL) {
    vTaskDelete(wifiTaskHandle);
    wifiTaskHandle = NULL;
  }
  
  if (webServerTaskHandle != NULL) {
    vTaskDelete(webServerTaskHandle);
    webServerTaskHandle = NULL;
  }
  
  if (mainTaskHandle != NULL) {
    vTaskDelete(mainTaskHandle);
    mainTaskHandle = NULL;
  }
  
  Serial.println("所有任务已停止");
}

bool TaskManager::isWiFiConnected() {
  return wifiConnected;
}

void TaskManager::setWiFiConnected(bool connected) {
  wifiConnected = connected;
}

bool TaskManager::isConfigMode() {
  return configMode;
}

void TaskManager::setConfigMode(bool configMode) {
  this->configMode = configMode;
}

// 尝试连接已保存的WiFi网络
bool TaskManager::connectToSavedWiFi() {
  String ssid = "";
  String password = "";
  
  if (wifiManager.loadWiFiCredentials(ssid, password)) {
    Serial.println("尝试连接到已保存的WiFi网络...");
    // 播放联网中，请稍后语音
    uartManager.playConnectingWiFi1();
    vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
    
    // 连接WiFi
    if (wifiManager.connectToWiFi(ssid.c_str(), password.c_str())) {
      setWiFiConnected(true);
      Serial.println("WiFi连接成功！");
      Serial.print("IP地址: ");
      Serial.println(wifiManager.getIPAddress());
      return true;
    } else {
      Serial.println("WiFi连接失败");
      // 播放网络连接失败语音
      uartManager.playWiFiConnectFailed();
      vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
      return false;
    }
  } else {
    Serial.println("没有保存的WiFi凭证");
    return false;
  }
}

void TaskManager::wifiTask(void* pvParameters) {
  TaskManager* taskManager = (TaskManager*)pvParameters;
  
  // 尝试连接已保存的WiFi
  if (!taskManager->connectToSavedWiFi()) {
    Serial.println("WiFi连接失败或没有保存的凭证，启动配网模式...");
    // 播放正在进入配网模式语音
    taskManager->uartManager.playEnteringConfigMode();
    vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
    taskManager->setConfigMode(true);
    taskManager->setWiFiConnected(false);
  }
  
  // 重连计数器，避免频繁进入配网模式
  int reconnectionAttempts = 0;
  const int MAX_RECONNECTION_ATTEMPTS = 3; // 最大重连次数
  
  while (true) {
    // 检查WiFi连接状态
    if (taskManager->isWiFiConnected()) {
      if (!taskManager->wifiManager.isConnected()) {
        // 先更新WiFi连接状态
        taskManager->setWiFiConnected(false);
        Serial.println("WiFi连接已断开，尝试重连...");
        // 播放网络连接失败语音
        taskManager->uartManager.playConnectingNetworkFailed();
        vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
        // 尝试重新连接
        if (!taskManager->connectToSavedWiFi()) {
          reconnectionAttempts++;
          Serial.printf("WiFi重连失败 (尝试 %d/%d)...\n", reconnectionAttempts, MAX_RECONNECTION_ATTEMPTS);
          
          // 达到最大重连次数后才启动配网模式
          if (reconnectionAttempts >= MAX_RECONNECTION_ATTEMPTS) {
            // 只有在当前未处于配网模式时才启动配网模式
            if (!taskManager->isConfigMode()) {
              Serial.println("达到最大重连次数，启动配网模式...");
              // 播放进入配网模式语音
              taskManager->uartManager.playEnteringConfigMode();
              vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
              taskManager->setConfigMode(true);
            }
            // 重置重连计数器
            reconnectionAttempts = 0;
          }
        } else {
          // 重连成功，重置计数器
          reconnectionAttempts = 0;
        }
      }
    } else if (!taskManager->isConfigMode()) {
      // WiFi未连接且不在配网模式下，尝试连接
      reconnectionAttempts++;
      Serial.printf("检测到WiFi未连接，尝试重连 (尝试 %d/%d)...\n", reconnectionAttempts, MAX_RECONNECTION_ATTEMPTS);
      
      // 尝试重新连接
      if (taskManager->connectToSavedWiFi()) {
        // 重连成功，重置计数器
        reconnectionAttempts = 0;
      } else if (reconnectionAttempts >= MAX_RECONNECTION_ATTEMPTS) {
        // 达到最大重连次数后启动配网模式
        Serial.println("达到最大重连次数，启动配网模式...");
        // 播放进入配网模式语音
        taskManager->uartManager.playEnteringConfigMode();
        vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
        taskManager->setConfigMode(true);
        // 重置重连计数器
        reconnectionAttempts = 0;
      }
    }
    
    // 任务延迟
    vTaskDelay(pdMS_TO_TICKS(5000)); // 5秒检查一次WiFi连接状态
  }
}

void TaskManager::webServerTask(void* pvParameters) {
  TaskManager* taskManager = (TaskManager*)pvParameters;
  
  while (true) {
    // 检查是否需要启动配网模式
    if (taskManager->isConfigMode()) {
      // 启动配网门户
      taskManager->webConfig.startConfigPortal();
      
      // 在配网模式下持续处理客户端请求，直到配网成功或超时
      while (taskManager->isConfigMode() && !taskManager->webConfig.isTimeout()) {
        taskManager->webConfig.handleClient();
        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms检查一次
      }
      
      // 如果是超时退出配网模式，重启设备
      if (taskManager->webConfig.isTimeout()) {
        Serial.println("配网超时，重启设备...");
        ESP.restart();
      }
    } else {
      // 处理Web服务器客户端请求
      taskManager->webConfig.handleClient();
    }
    
    // 任务延迟
    vTaskDelay(pdMS_TO_TICKS(100)); // 100ms检查一次
  }
}

void TaskManager::mainTask(void* pvParameters) {
  TaskManager* taskManager = (TaskManager*)pvParameters;
  
  // 上次的WiFi状态，用于状态变化监测
  bool lastWiFiConnected = taskManager->isWiFiConnected();
  bool lastConfigMode = taskManager->isConfigMode();
  String lastSSID = "";
  
  // 初始化boot按键引脚（ESP32的boot按键通常连接到GPIO0）
  const int BOOT_BUTTON_PIN = 0;
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  
  while (true) {
    bool currentWiFiConnected = taskManager->isWiFiConnected();
    bool currentConfigMode = taskManager->isConfigMode();
    String currentSSID = currentWiFiConnected ? taskManager->wifiManager.getSSID() : "";
    
    // 检测boot按键是否被按下
    if (digitalRead(BOOT_BUTTON_PIN) == LOW) {
      if (currentConfigMode) {
        // 当前已是配网模式，按下boot键退出配网模式
        Serial.println("检测到boot按键按下，退出配网模式...");
        taskManager->setConfigMode(false);
        taskManager->setWiFiConnected(false);
        // 播放退出配网模式语音
        taskManager->uartManager.playExitConfigMode();
        Serial.println("已退出配网模式，系统将重新尝试连接WiFi");
        vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
        
        // 立即尝试连接已保存的WiFi
        taskManager->connectToSavedWiFi();
      } else {
        // 当前不是配网模式，按下boot键进入配网模式
        Serial.println("检测到boot按键按下，正在进入配网模式...");
        taskManager->setConfigMode(true);
        taskManager->setWiFiConnected(false);
        // 播放手动进入配网模式语音
        taskManager->uartManager.playManualConfigMode();
      }
      
      // 等待按键释放，避免重复触发
      while (digitalRead(BOOT_BUTTON_PIN) == LOW) {
        vTaskDelay(pdMS_TO_TICKS(50));
      }
    }
    
    // 只在状态发生变化时输出系统状态信息
    if (currentWiFiConnected != lastWiFiConnected || 
        currentConfigMode != lastConfigMode || 
        (currentWiFiConnected && currentSSID != lastSSID)) {
      
      Serial.println();
      Serial.println("===================================");
      Serial.println("             系统状态信息          ");
      Serial.println("===================================");
      
      if (currentWiFiConnected) {
        // 再次检查WiFi是否真的连接，防止状态不一致
        if (taskManager->wifiManager.isConnected()) {
          String ssid = taskManager->wifiManager.getSSID();
          if (!ssid.isEmpty()) {
            Serial.print("WiFi状态: 已连接到 ");
            Serial.print(ssid);
            Serial.print(" (信号强度: ");
            Serial.print(taskManager->wifiManager.getRSSI());
            Serial.println(" dBm)");
            Serial.print("IP地址: ");
            Serial.println(taskManager->wifiManager.getIPAddress());
            // 播放WiFi连接成功语音
            taskManager->uartManager.playWiFiConnected();
          } else {
            Serial.println("WiFi状态: 连接状态异常");
          }
        } else {
        // 如果isWiFiConnected为true但实际未连接，更新状态并播放错误语音
        Serial.println("WiFi状态: 连接状态异常，正在更新并尝试重连...");
        taskManager->setWiFiConnected(false);
        // 播放网络连接失败语音
        taskManager->uartManager.playConnectingNetworkFailed();
        vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
        // 尝试重新连接WiFi
        taskManager->connectToSavedWiFi();
      }
      } else if (currentConfigMode) {
        Serial.println("WiFi状态: 配网模式");
        Serial.print("配网门户IP地址: ");
        Serial.println(taskManager->webConfig.getPortalIP());
      } else {
        Serial.println("WiFi状态: 未连接");
        // 由wifiTask负责重连逻辑，这里仅显示状态
      }
      
      Serial.println("===================================");
      
      // 更新状态记录
      lastWiFiConnected = currentWiFiConnected;
      lastConfigMode = currentConfigMode;
      lastSSID = currentSSID;
    }
    // 任务延迟
    vTaskDelay(pdMS_TO_TICKS(1000)); // 1秒检查一次状态变化
  }
}