#include "task_manager.h"
#include "hardware/gpio.h"
#include "display/oled.h"
#include "config/config.h"
#include "config/settings.h"
#include <ArduinoLog.h>

// 任务句柄
TaskHandle_t wifiTaskHandle = NULL;
TaskHandle_t webServerTaskHandle = NULL;
TaskHandle_t mainTaskHandle = NULL;

// 全局TaskManager实例指针，用于静态回调函数
static TaskManager* globalTaskManager = NULL;

TaskManager::TaskManager(WiFiManager& wifiManager, WebConfig& webConfig, UARTManager& uartManager)
  : wifiManager(wifiManager), webConfig(webConfig), uartManager(uartManager),
    wifiConnected(false), configMode(false), mqttConnected(false), heartbeatPublisher(NULL) {
  // 保存全局实例指针
  globalTaskManager = this;
  
  // 初始化GPIO管理器
  gpioManager = new GPIOManager();
  gpioManager->setUARTManager(&uartManager);
  gpioManager->initialize();
  
  // 初始化MQTT管理器
  mqttManager = new MQTTManager();
  mqttManager->initialize(wifiClient);
  
  // 设置MQTT连接状态回调
  mqttManager->setConnectionCallback(&TaskManager::mqttConnectionCallback);
  
  // 设置MQTT消息回调
  mqttManager->setMessageCallback(&TaskManager::mqttMessageCallback);
  
  // 添加订阅主题
  mqttManager->addSubscriptionTopic(MQTT_TOPIC_COMMAND, 1);
  // MQTT_TOPIC_STATUS 用于发布设备心跳，不再订阅，避免接收自身心跳消息

  // 初始化心跳发布器
  heartbeatPublisher = new HeartbeatPublisher(*mqttManager, wifiManager);

  Log.notice("[task_manager] MQTT管理器与心跳发布器初始化完成\n");
}

void TaskManager::initializeHeartbeat() {
  if (heartbeatPublisher) {
    heartbeatPublisher->initialize();
  }
}

/**
 * 解析MQTT消息中的action字段
 * @param message 消息字符串
 * @param action 输出参数，存储解析出的action值
 * @return 是否解析成功
 */
bool TaskManager::parseMqttAction(const char* message, char* action, size_t actionSize) {
  if (!message || !action || actionSize == 0) {
    return false;
  }
  
  // 查找action字段，支持多种格式
  char* actionStart = strstr(message, "action:");
  if (!actionStart) {
    // 尝试查找带引号的格式 "action":
    actionStart = strstr(message, "\"action\":");
    if (actionStart) {
      actionStart += 9; // 跳过 "action":
    }
  } else {
    actionStart += 7; // 跳过 action:
  }
  
  if (!actionStart) {
    return false;
  }
  
  // 跳过可能的空格
  while (*actionStart == ' ' || *actionStart == '\t') {
    actionStart++;
  }
  
  // 处理带引号的值
  bool quoted = false;
  if (*actionStart == '"') {
    quoted = true;
    actionStart++;
  }
  
  // 查找action值的结束位置
  char* actionEnd;
  if (quoted) {
    actionEnd = strchr(actionStart, '"');
  } else {
    actionEnd = strpbrk(actionStart, ",}\t\n\r ");
  }
  
  if (!actionEnd && *actionStart == '\0') {
    return false;
  }
  
  int actionLength = actionEnd ? (actionEnd - actionStart) : strlen(actionStart);
  if (actionLength <= 0 || actionLength >= actionSize) {
    return false;
  }
  
  // 复制action值
  memcpy(action, actionStart, actionLength);
  action[actionLength] = '\0';
  
  return true;
}

TaskManager::~TaskManager() {
  // 析构函数，停止所有任务
  stopAllTasks();
  
  // 释放心跳发布器资源
  if (heartbeatPublisher) {
    delete heartbeatPublisher;
    heartbeatPublisher = NULL;
  }
  
  // 释放MQTT管理器资源
  if (mqttManager) {
    delete mqttManager;
    mqttManager = NULL;
  }
  
  // 释放GPIO管理器资源
  if (gpioManager) {
    delete gpioManager;
    gpioManager = NULL;
  }
}

void TaskManager::initializeTasks() {
  // 创建所有任务
  xTaskCreate(
    wifiTask,
    "WiFi Task",
    WIFI_TASK_STACK_SIZE,
    this,
    WIFI_TASK_PRIORITY,
    &wifiTaskHandle
  );
  
  xTaskCreate(
    webServerTask,
    "Web Server Task",
    WEB_SERVER_TASK_STACK_SIZE,
    this,
    WEB_SERVER_TASK_PRIORITY,
    &webServerTaskHandle
  );
  
  xTaskCreate(
    mainTask,
    "Main Task",
    MAIN_TASK_STACK_SIZE,
    this,
    MAIN_TASK_PRIORITY,
    &mainTaskHandle
  );
  
  Log.notice("[task_manager] 所有任务初始化完成\n");
}

void TaskManager::startAllTasks() {
  // 任务已经在initializeTasks中创建并启动
  Log.notice("[task_manager] 系统初始化完成，所有任务已启动\n");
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
  
  Log.notice("[task_manager] 所有任务已停止\n");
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
    if (ssid.isEmpty() || password.isEmpty()) {
      Log.error("[task_manager] 保存的WiFi凭证为空\n");
      return false;
    }
    
    Log.notice("[task_manager] 尝试连接到已保存的WiFi网络: %s\n", ssid.c_str());
    // 播放联网中，请稍后语音
    uartManager.playConnectingWiFi1();
    vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
    
    // 连接WiFi，使用配置参数
    if (wifiManager.connectToWiFi(ssid.c_str(), password.c_str(), WIFI_MAX_RETRIES, WIFI_CONNECT_TIMEOUT)) {
      setWiFiConnected(true);
      // 注意：此处不解除"启动时静音"，需等服务器(MQTT)连接成功后再解除，
      // 否则"WiFi连接成功"和"服务器连接成功"语音会在启动静音下误播放
      Log.notice("[task_manager] WiFi连接成功！\n");
      // WiFi已就绪，此时同步NTP时间（需在联网后调用configTime才能真正同步）
      initializeHeartbeat();
      // 播放网络连接成功语音
      // 这里因为在MQTT里播放过了，所以不再播放
      return true;
    } else {
      Log.error("[task_manager] WiFi连接失败\n");
      // 播放网络连接失败语音
      uartManager.playWiFiConnectFailed();
      vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
      return false;
    }
  } else {
    Log.notice("[task_manager] 没有保存的WiFi凭证\n");
    return false;
  }
}

void TaskManager::wifiTask(void* pvParameters) {
  TaskManager* taskManager = (TaskManager*)pvParameters;
  
  // 初始连接重试计数器
  int initialConnectionAttempts = 0;
  const int MAX_INITIAL_CONNECTION_ATTEMPTS = 3; // 最大初始连接尝试次数
  
  // 尝试连接已保存的WiFi，最多尝试MAX_INITIAL_CONNECTION_ATTEMPTS次
  bool initialConnected = false;
  while (initialConnectionAttempts < MAX_INITIAL_CONNECTION_ATTEMPTS) {
    if (taskManager->connectToSavedWiFi()) {
      initialConnected = true;
      break;
    } else {
      initialConnectionAttempts++;
      Log.notice("[task_manager] 初始WiFi连接尝试 %d/%d 失败\n", initialConnectionAttempts, MAX_INITIAL_CONNECTION_ATTEMPTS);
      // OLED显示连接失败提示
      OLEDManager::getInstance().notifyConnectFailed();
      
      if (initialConnectionAttempts < MAX_INITIAL_CONNECTION_ATTEMPTS) {
        // 重试前延迟，避免过于频繁
        unsigned long delayMs = 2000 * (1 << initialConnectionAttempts); // 指数退避
        if (delayMs > 10000) delayMs = 10000; // 最大10秒
        Log.notice("[task_manager] 将在%d毫秒后重试初始连接...\n", delayMs);
        vTaskDelay(pdMS_TO_TICKS(delayMs));
      }
    }
  }
  
  if (!initialConnected) {
    Log.notice("[task_manager] WiFi连接失败或没有保存的凭证，启动配网模式...\n");
    // 播放正在进入配网模式语音
    taskManager->uartManager.playEnteringConfigMode();
    vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
    taskManager->setConfigMode(true);
    taskManager->setWiFiConnected(false);
    // 设置配网模式请求标志
    WiFiManager::setConfigModeRequested(true);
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
        Log.notice("[task_manager] WiFi连接已断开，尝试重连...\n");
        // 播放网络连接失败语音
        taskManager->uartManager.playConnectingNetworkFailed();
        vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
        // 尝试重新连接
        if (!taskManager->connectToSavedWiFi()) {
          reconnectionAttempts++;
          Log.notice("[task_manager] WiFi重连失败 (尝试 %d/%d)...\n", reconnectionAttempts, MAX_RECONNECTION_ATTEMPTS);
          // OLED显示连接失败提示
          OLEDManager::getInstance().notifyConnectFailed();
          
          // 达到最大重连次数后才启动配网模式
          if (reconnectionAttempts >= MAX_RECONNECTION_ATTEMPTS) {
            // 只有在当前未处于配网模式时才启动配网模式
            if (!taskManager->isConfigMode()) {
              Log.notice("[task_manager] 达到最大重连次数，启动配网模式...\n");
              // 播放进入配网模式语音
              taskManager->uartManager.playEnteringConfigMode();
              vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
              taskManager->setConfigMode(true);
              // 设置配网模式请求标志
              WiFiManager::setConfigModeRequested(true);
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
      Log.notice("[task_manager] 检测到WiFi未连接，尝试重连 (尝试 %d/%d)...\n", reconnectionAttempts, MAX_RECONNECTION_ATTEMPTS);
      
      // 尝试重新连接
      if (taskManager->connectToSavedWiFi()) {
        // 重连成功，重置计数器
        reconnectionAttempts = 0;
      } else {
        // OLED显示连接失败提示
        OLEDManager::getInstance().notifyConnectFailed();
        if (reconnectionAttempts >= MAX_RECONNECTION_ATTEMPTS) {
          // 达到最大重连次数后启动配网模式
          Log.notice("[task_manager] 达到最大重连次数，启动配网模式...\n");
          // 播放进入配网模式语音
          taskManager->uartManager.playEnteringConfigMode();
          vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
          taskManager->setConfigMode(true);
          // 设置配网模式请求标志
          WiFiManager::setConfigModeRequested(true);
          // 重置重连计数器
          reconnectionAttempts = 0;
        }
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
      
      // 在配网模式下持续处理客户端请求，直到配网成功
      while (taskManager->isConfigMode()) {
        taskManager->webConfig.handleClient();
        vTaskDelay(pdMS_TO_TICKS(100)); // 100ms检查一次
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
  
  // 初始化boot按键引脚
  pinMode(BOOT_BUTTON_PIN, INPUT_PULLUP);
  
  // 按键状态变量
  bool buttonPressed = false;
  unsigned long buttonPressTime = 0;
  
  while (true) {
    bool currentWiFiConnected = taskManager->isWiFiConnected();
    bool currentConfigMode = taskManager->isConfigMode();
    String currentSSID = currentWiFiConnected ? taskManager->wifiManager.getSSID() : "";
    
    // 驱动OLED显示屏状态（联网前显示配网/连接提示，联网后显示时间、RSSI与状态）
    OLEDManager& oled = OLEDManager::getInstance();
    oled.feed(currentWiFiConnected, currentConfigMode, taskManager->mqttConnected,
              taskManager->wifiManager.getRSSI(),
              (currentWiFiConnected ? currentSSID.c_str() : ""),
              (currentWiFiConnected ? taskManager->wifiManager.getIPAddress().c_str() : ""));
    // 夜间静音状态传递给OLED用于显示静音图标
    oled.setMute(taskManager->uartManager.isNightMute());
    oled.update();
    
    // 检测boot按键是否被按下（带去抖）
    bool reading = digitalRead(BOOT_BUTTON_PIN) == LOW;
    
    if (reading != buttonPressed) {
      buttonPressTime = millis();
      buttonPressed = reading;
    }
    
    if (buttonPressed && (millis() - buttonPressTime > BUTTON_DEBOUNCE_TIME)) {
      // 停止MQTT服务，防止在状态切换过程中触发重连
      if (taskManager->mqttManager) {
        Log.notice("[task_manager] 停止MQTT服务...\n");
        taskManager->mqttManager->stopConnection();
        // 添加短暂延迟，确保MQTT断开操作完成
        vTaskDelay(pdMS_TO_TICKS(100));
      }
      
      if (currentConfigMode) {
        // 当前已是配网模式，按下boot键退出配网模式
        Log.notice("[task_manager] 检测到boot按键按下，退出配网模式...\n");
        
        // 断开WiFi连接（如果已连接）
        if (taskManager->wifiManager.isConnected()) {
          Log.notice("[task_manager] 断开WiFi连接...\n");
          taskManager->wifiManager.disconnect();
        }
        
        taskManager->setConfigMode(false);
        taskManager->setWiFiConnected(false);
        // 清除配网模式请求标志，恢复正常的WiFi连接流程
        WiFiManager::setConfigModeRequested(false);

        // OLED显示"已退出配网模式"
        OLEDManager::getInstance().notifyExitedConfig();
        // 播放退出配网模式语音
        Log.notice("[task_manager] 已退出配网模式，系统将重新连接已保存的WiFi\n");
        taskManager->uartManager.playExitConfigMode();
        vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
        
        // 重新启动MQTT连接
        if (taskManager->mqttManager) {
          taskManager->mqttManager->startConnection();
        }
        
        // 立即尝试连接已保存的WiFi
        taskManager->connectToSavedWiFi();
      } else {
        // 当前不是配网模式，按下boot键进入配网模式
        Log.notice("[task_manager] 检测到boot按键按下，正在进入配网模式...\n");
        
        // 断开WiFi连接
        if (taskManager->wifiManager.isConnected()) {
          Log.notice("[task_manager] 断开WiFi连接...\n");
          taskManager->wifiManager.disconnect();
        }
        
        taskManager->setConfigMode(true);
        taskManager->setWiFiConnected(false);
        // 设置配网模式请求标志，让阻塞的WiFi连接循环尽快退出
        WiFiManager::setConfigModeRequested(true);
        // OLED显示"正在进入配网模式"
        OLEDManager::getInstance().notifyEnteringConfig();
        // 播放手动进入配网模式语音
        taskManager->uartManager.playManualConfigMode();
        vTaskDelay(pdMS_TO_TICKS(2000)); // 等待语音播放完毕
      }
      
      // 等待按键释放，避免重复触发
      while (digitalRead(BOOT_BUTTON_PIN) == LOW) {
        vTaskDelay(pdMS_TO_TICKS(50));
      }
      
      // 重置按键状态
      buttonPressed = false;
    }
    
    // 只在状态发生变化时输出系统状态信息
    if (currentWiFiConnected != lastWiFiConnected || 
        currentConfigMode != lastConfigMode || 
        (currentWiFiConnected && currentSSID != lastSSID)) {
      
      
      if (currentWiFiConnected) {
        // 再次检查WiFi是否真的连接，防止状态不一致
        if (taskManager->wifiManager.isConnected()) {
          String ssid = taskManager->wifiManager.getSSID();
          if (!ssid.isEmpty()) {
            Log.notice("[task_manager] WiFi状态: 已连接到 %s (信号强度: %d dBm)\n", ssid.c_str(), taskManager->wifiManager.getRSSI());
            Log.notice("[task_manager] IP地址: %s\n", taskManager->wifiManager.getIPAddress().c_str());
            // 播放WiFi连接成功语音
            taskManager->uartManager.playWiFiConnected();
            vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
            // OLED显示"WiFi连接成功"（在语音播放完毕后设置，确保屏幕能看到）
            OLEDManager::getInstance().notifyWiFiConnected();
            
            // WiFi连接成功，启动MQTT连接
            if (!taskManager->mqttConnected) {
              Log.notice("[task_manager] WiFi连接成功，开始连接MQTT服务器...\n");
              // 使用配置的MQTT服务器参数
              taskManager->mqttManager->connect(MQTT_SERVER_HOST, MQTT_SERVER_PORT, MQTT_CLIENT_ID, MQTT_USERNAME, MQTT_PASSWORD);
            }
          } else {
        Log.notice("[task_manager] WiFi状态: 连接状态异常，检查WiFi实际连接状态...\n");
        
        // 检查WiFi实际连接状态
        if (!taskManager->wifiManager.isConnected()) {
          Log.notice("[task_manager] WiFi实际未连接，尝试重连...\n");
          taskManager->setWiFiConnected(false);
          // 播放网络连接失败语音
          taskManager->uartManager.playConnectingNetworkFailed();
          vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
          // 尝试重新连接WiFi
          taskManager->connectToSavedWiFi();
        } else {
          // SSID为空说明WiFi连接存在问题，应该重新连接
          Log.notice("[task_manager] WiFi实际已连接，但SSID为空，重新连接WiFi...\n");
          taskManager->setWiFiConnected(false);
          // 播放网络连接失败语音
          taskManager->uartManager.playConnectingNetworkFailed();
          vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
          // 断开当前WiFi连接并重新连接
          taskManager->wifiManager.disconnect();
          vTaskDelay(pdMS_TO_TICKS(1000)); // 等待断开完成
          // 尝试重新连接WiFi
          taskManager->connectToSavedWiFi();
        }
      }
        } else {
          // 如果isWiFiConnected为true但实际未连接，更新状态并播放错误语音
          Log.notice("[task_manager] WiFi状态: 连接状态异常，正在更新并尝试重连...\n");
          taskManager->setWiFiConnected(false);
          // 播放网络连接失败语音
          taskManager->uartManager.playConnectingNetworkFailed();
          vTaskDelay(pdMS_TO_TICKS(3000)); // 等待语音播放完毕
          // 尝试重新连接WiFi
          taskManager->connectToSavedWiFi();
        }
      } else if (currentConfigMode) {
        Log.notice("[task_manager] WiFi状态: 配网模式\n");
        Log.notice("[task_manager] 配网门户IP地址: %s\n", taskManager->webConfig.getPortalIP().toString().c_str());
      } else {
        Log.notice("[task_manager] WiFi状态: 未连接\n");
        // 由wifiTask负责重连逻辑，这里仅显示状态
      }
      
      // 更新状态记录
      lastWiFiConnected = currentWiFiConnected;
      lastConfigMode = currentConfigMode;
      lastSSID = currentSSID;
    }
    // 处理GPIO非阻塞动作复位
    if (taskManager->gpioManager) {
      taskManager->gpioManager->loop();
    }
    
    // 处理MQTT消息和重连（仅在非配网模式下）
    if (taskManager->mqttManager && !currentConfigMode) {
      taskManager->mqttManager->loop();
    }
    
    // 发布设备心跳状态（仅在非配网模式下）
    if (taskManager->heartbeatPublisher && !currentConfigMode) {
      taskManager->heartbeatPublisher->loop();
    }
    
    // 任务延迟
    vTaskDelay(pdMS_TO_TICKS(10)); // 10ms检查一次，提高按键响应速度
  }
}

// MQTT连接状态回调函数
void TaskManager::mqttConnectionCallback(bool connected, const char* reason) {
  if (globalTaskManager) {
    globalTaskManager->mqttConnected = connected;
    Log.notice("[task_manager] MQTT连接状态变化: %s, 原因: %s\n", connected ? "已连接" : "未连接", reason);
    
    // 根据连接状态播放相应的语音
    if (connected) {
      // OLED与语音同时提示"服务器连接成功"
      OLEDManager::getInstance().notifyServerConnected();
      // 播放服务器连接成功语音（异步发送，不阻塞主任务，保证OLED同步刷新）
      globalTaskManager->uartManager.playServerConnected();
      // 服务器已连接，解除"启动时静音"，语音模块恢复发声
      // （放在语音播报之后，确保启动阶段的连接成功播报在静音下不播放）
      globalTaskManager->uartManager.setNetworkReady(true);
    } else {
      // OLED与语音提示"连接已断开"
      OLEDManager::getInstance().notifyServerDisconnected();
      // 播放服务器断开连接语音
      globalTaskManager->uartManager.playServerDisconnected();
      vTaskDelay(pdMS_TO_TICKS(4000)); // 等待语音播放完毕
    }
  }
}

// MQTT消息回调函数
void TaskManager::mqttMessageCallback(const char* topic, const byte* payload, unsigned int length) {
  if (globalTaskManager) {
    // 1. 消息接收验证：确保payload和length有效
    if (!payload || length == 0) {
      Log.error("[task_manager] 收到空MQTT消息\n");
      return;
    }
    
    // 先复制到临时数组，用于日志输出
    char tempLog[64];
    int logLength = length > 60 ? 60 : length;
    memcpy(tempLog, payload, logLength);
    tempLog[logLength] = '\0';
    Log.notice("[task_manager] 收到MQTT消息，主题: %s, 长度: %d, 内容：%s\n", topic, length, tempLog);
    
    // 检查是否是smart-door/command主题
    if (strcmp(topic, "smart-door/command") == 0) {
      Log.notice("[task_manager] 收到命令消息，开始解析...\n");
      
      // 转换payload为字符串
      char message[256];
      if (length >= sizeof(message)) {
        Log.error("[task_manager] 消息长度超过限制\n");
        return;
      }
      memcpy(message, payload, length);
      message[length] = '\0';
      
      // 2. 使用封装的函数解析action字段
      bool hasValidFormat = false;
      char action[32] = {0};
      
      if (parseMqttAction(message, action, sizeof(action))) {
        hasValidFormat = true;
        Log.notice("[task_manager] 解析成功，action: %s\n", action);
      }
      
      // 3. 验证action值是否有效
      if (hasValidFormat) {
        if (strcmp(action, "on") == 0 || strcmp(action, "off") == 0 ||
            strcmp(action, "stop") == 0 || strcmp(action, "lock") == 0) {
          Log.notice("[task_manager] 解析到有效的action: %s\n", action);
          
          // OLED即时显示指令执行状态（如"正在开门"），GPIO动作为非阻塞
          OLEDManager::getInstance().notifyCommandExecuting(action);
          
          // 执行GPIO动作
          if (globalTaskManager->gpioManager) {
            globalTaskManager->gpioManager->executeAction(action);
          }

        } else {
          Log.error("[task_manager] 无效的action值: %s\n", action);
          Log.notice("[task_manager] 有效的action值为: on, off, stop, lock\n");
        }
      } else {
        // 5. 错误处理：给出明确提示
        Log.error("[task_manager] 消息格式错误，无法解析: %s\n", message);
        Log.notice("[task_manager] 支持的格式: {\"action\":\"on\"} 或 {action:on}\n");
      }
    }
  }
}