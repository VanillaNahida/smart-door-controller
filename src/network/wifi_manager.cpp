#include "wifi_manager.h"
#include <ArduinoLog.h>

// 定义全局常量
const char* AP_SSID = "智能门控制器";

// 配网模式请求标志（静态成员定义）
volatile bool WiFiManager::configModeRequested = false;

// 检查是否有配网模式请求
bool WiFiManager::isConfigModeRequested() {
  return configModeRequested;
}

// 设置配网模式请求标志
void WiFiManager::setConfigModeRequested(bool requested) {
  configModeRequested = requested;
}

WiFiManager::WiFiManager() {
  // 构造函数，不需要特别初始化
}

WiFiManager::~WiFiManager() {
  // 析构函数，断开WiFi连接
  disconnect();
}

bool WiFiManager::connectToWiFi() {
  String ssid, password;
  
  // 尝试加载已保存的WiFi凭证
  if (!loadWiFiCredentials(ssid, password)) {
    Log.notice("[wifi_manager] 没有保存的WiFi信息\n");
    return false;
  }
  
  return connectToWiFi(ssid.c_str(), password.c_str());
}

bool WiFiManager::connectToWiFi(const char* ssid, const char* password, int maxRetries, unsigned long timeoutMs) {
  // 简化输出，避免重复
  Log.notice("[wifi_manager] 尝试连接: %s (最大重试%d次，超时%d秒)\n", ssid, maxRetries, timeoutMs / 1000);
  
  // 设置WiFi模式为STA
  WiFi.mode(WIFI_STA);
  
  int retryCount = 0;
  while (retryCount <= maxRetries) {
    if (retryCount > 0) {
      Log.notice("[wifi_manager] 重试连接: %s (尝试%d/%d)\n", ssid, retryCount, maxRetries);
    }
    
    // 开始连接
    WiFi.begin(ssid, password);
    unsigned long startTime = millis();
    
    // 等待连接成功或超时，不输出点号
    while (WiFi.status() != WL_CONNECTED && millis() - startTime < timeoutMs) {
      // 若已进入配网模式，立即中止连接
      if (WiFiManager::isConfigModeRequested()) {
        Log.notice("[wifi_manager] 检测到配网模式请求，中止WiFi连接\n");
        WiFi.disconnect(true);
        return false;
      }
      delay(500);
    }
    
    if (WiFi.status() == WL_CONNECTED) {
      // 连接成功，详细信息由mainTask输出
      Log.notice("[wifi_manager] 连接成功: %s\n", ssid);
      return true;
    } else {
      // 记录具体的失败原因
      wl_status_t status = WiFi.status();
      switch (status) {
        case WL_NO_SSID_AVAIL:
          Log.error("[wifi_manager]  错误: 找不到网络 %s\n", ssid);
          break;
        case WL_CONNECT_FAILED:
          Log.error("[wifi_manager] 错误: 连接失败 (密码错误或认证失败)\n");
          break;
        case WL_IDLE_STATUS:
          Log.error("[wifi_manager] 错误: 空闲状态\n");
          break;
        case WL_DISCONNECTED:
          Log.error("[wifi_manager] 错误: 断开连接\n");
          break;
        default:
          Log.error("[wifi_manager] 错误: 未知错误代码 %d\n", status);
          break;
      }
      
      retryCount++;
      if (retryCount <= maxRetries) {
        // 重试前延迟，避免过于频繁
        unsigned long delayMs = 1000 * (1 << (retryCount - 1)); // 指数退避
        if (delayMs > 5000) delayMs = 5000; // 最大5秒
        Log.notice("[wifi_manager] 将在%d毫秒后重试...\n", delayMs);
        delay(delayMs);
      }
    }
  }
  
  Log.error("[wifi_manager] 连接失败: %s (已尝试%d次)\n", ssid, maxRetries + 1);
  return false;
}

bool WiFiManager::connectToWiFi(const char* ssid, const char* password) {
  // 默认参数：3次重试，20秒超时
  return connectToWiFi(ssid, password, 3, 20000);
}

bool WiFiManager::isConnected() {
  return WiFi.status() == WL_CONNECTED;
}

String WiFiManager::getSSID() {
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.SSID();
  }
  return "";
}

String WiFiManager::getIPAddress() {
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.localIP().toString();
  }
  return "";
}

int WiFiManager::getRSSI() {
  if (WiFi.status() == WL_CONNECTED) {
    return WiFi.RSSI();
  }
  return 0;
}

void WiFiManager::disconnect() {
  WiFi.disconnect(true);
  Log.notice("[wifi_manager] WiFi已断开连接\n");
}

void WiFiManager::setMode(wifi_mode_t mode) {
  WiFi.mode(mode);
}

void WiFiManager::saveWiFiCredentials(const char* ssid, const char* password) {
  preferences.begin("wifi", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
  Log.notice("[wifi_manager] WiFi凭证已保存\n");
}

bool WiFiManager::loadWiFiCredentials(String& ssid, String& password) {
  preferences.begin("wifi", false);
  ssid = preferences.getString("ssid", "");
  password = preferences.getString("password", "");
  preferences.end();
  
  return !ssid.isEmpty() && !password.isEmpty();
}