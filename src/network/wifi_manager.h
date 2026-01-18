#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <Preferences.h>

// 定义WiFi配网热点的名称
extern const char* AP_SSID;
// 定义配网超时时间(毫秒)
extern const unsigned long CONFIG_TIMEOUT;

// WiFi管理类
class WiFiManager {
public:
  WiFiManager();
  ~WiFiManager();
  
  // 尝试连接到已保存的WiFi网络
  bool connectToWiFi();
  
  // 连接到指定的WiFi网络
  bool connectToWiFi(const char* ssid, const char* password);
  
  // 连接到指定的WiFi网络（带重试和超时参数）
  bool connectToWiFi(const char* ssid, const char* password, int maxRetries, unsigned long timeoutMs);
  
  // 检查WiFi连接状态
  bool isConnected();
  
  // 获取当前连接的WiFi信息
  String getSSID();
  String getIPAddress();
  int getRSSI();
  
  // 断开WiFi连接
  void disconnect();
  
  // 设置WiFi模式
  void setMode(wifi_mode_t mode);
  
  // 保存WiFi信息到Preferences
  void saveWiFiCredentials(const char* ssid, const char* password);
  
  // 从Preferences加载WiFi信息
  bool loadWiFiCredentials(String& ssid, String& password);
  
private:
  Preferences preferences;
};

#endif // WIFI_MANAGER_H