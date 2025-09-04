#ifndef WEB_CONFIG_H
#define WEB_CONFIG_H

#include <WebServer.h>
#include "wifi_manager.h"
#include "uart_manager.h"

// Web配网类
class WebConfig {
public:
  WebConfig(WiFiManager& wifiManager, UARTManager& uartManager);
  ~WebConfig();
  
  // 启动WiFi配网门户
  void startConfigPortal();
  
  // 处理HTTP请求
  void handleClient();
  
  // 扫描WiFi网络
  String scanWiFiNetworks();
  
  // 检查配网是否超时
  bool isTimeout();
  
  // 获取配网门户的IP地址
  IPAddress getPortalIP();
  
private:
  WiFiManager& wifiManager; // 引用WiFi管理器
  UARTManager& uartManager; // 引用UART管理器
  WebServer server;         // Web服务器
  String wifiList;          // 存储扫描到的WiFi网络信息
  unsigned long portalStartTime; // 配网门户启动时间
  
  // 初始化Web服务器路由
  void initRoutes();
  
  // 生成配网页面HTML
  String getConfigPageHTML();
  
  // 处理根路径请求
  void handleRoot();
  
  // 处理重新扫描WiFi请求
  void handleRescan();
  
  // 处理WiFi连接请求
  void handleConnect();
};

#endif // WEB_CONFIG_H