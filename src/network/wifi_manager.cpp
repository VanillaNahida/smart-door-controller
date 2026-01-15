#include "wifi_manager.h"
#include <ArduinoLog.h>

// 定义全局常量
const char* AP_SSID = "智能门控制器";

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
    Log.notice("没有保存的WiFi信息\n");
    return false;
  }
  
  return connectToWiFi(ssid.c_str(), password.c_str());
}

bool WiFiManager::connectToWiFi(const char* ssid, const char* password) {
  // 简化输出，避免重复
  Log.notice("[WiFi] 尝试连接: %s\n", ssid);
  
  // 设置WiFi模式为STA
  WiFi.mode(WIFI_STA);
  
  // 开始连接
  WiFi.begin(ssid, password);
  unsigned long startTime = millis();
  
  // 等待连接成功或超时，不输出点号
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 15000) { // 15秒超时
    delay(500);
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    // 连接成功，详细信息由mainTask输出
    return true;
  } else {
    Log.notice("[WiFi] 连接失败: %s\n", ssid);
    return false;
  }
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
  Log.notice("WiFi已断开连接\n");
}

void WiFiManager::setMode(wifi_mode_t mode) {
  WiFi.mode(mode);
}

void WiFiManager::saveWiFiCredentials(const char* ssid, const char* password) {
  preferences.begin("wifi", false);
  preferences.putString("ssid", ssid);
  preferences.putString("password", password);
  preferences.end();
  Log.notice("WiFi凭证已保存\n");
}

bool WiFiManager::loadWiFiCredentials(String& ssid, String& password) {
  preferences.begin("wifi", false);
  ssid = preferences.getString("ssid", "");
  password = preferences.getString("password", "");
  preferences.end();
  
  return !ssid.isEmpty() && !password.isEmpty();
}