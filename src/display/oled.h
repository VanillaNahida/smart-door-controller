#ifndef OLED_H
#define OLED_H

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include "config/config.h"

// 根据配置选择 32 或 64 行高的 SSD1306 驱动
#if OLED_DISPLAY_HEIGHT == 64
  typedef U8G2_SSD1306_128X64_NONAME_F_HW_I2C OledDisplay;
#else
  typedef U8G2_SSD1306_128X32_UNIVISION_F_HW_I2C OledDisplay;
#endif

// OLED 显示器管理器（单例）
// 负责根据设备运行状态在屏幕上显示对应信息，过长的中文字符采用横向滚动
class OLEDManager {
public:
  static OLEDManager& getInstance();

  // 初始化显示屏（I2C、分辨率）
  bool begin();

  // 主循环，周期性调用以刷新屏幕并驱动滚动/时钟
  void update();

  // 实时状态喂入：每次 update 前由主任务传入当前设备状态
  void feed(bool wifiConnected, bool configMode, bool mqttConnected,
            int rssi, const char* ssid, const char* ip);

  // 设置夜间静音状态（为true时主界面右上角显示静音图标）
  void setMute(bool active);

  // 事件通知
  void notifyConnectFailed();                   // WiFi连接失败提示
  void notifyProvisionSuccess();                // 配网成功，设备即将重启
  void notifyEnteringConfig();                  // 正在进入配网模式
  void notifyExitedConfig();                    // 已退出配网模式
  void notifyWiFiConnected();                   // WiFi连接成功
  void notifyServerConnected();                 // 服务器(MQTT)连接成功
  void notifyServerDisconnected();              // 服务器(MQTT)连接断开（屏幕持续显示"连接已断开"）
  void notifyCommandExecuting(const char* action); // 指令执行中("正在开门"等)

private:
  OLEDManager();
  ~OLEDManager();

  // 屏幕显示模式
  enum Screen {
    SCREEN_STARTUP,          // 启动界面：标题 + 版本号
    SCREEN_INITIALIZING,     // 正在初始化
    SCREEN_CONNECTING,       // 正在连接WiFi
    SCREEN_CONNECT_FAIL,     // 连接失败，请检查密码
    SCREEN_GOING_CONFIG,     // 正在进入配网模式
    SCREEN_LEFT_CONFIG,      // 已退出配网模式
    SCREEN_PROVISIONING,     // 配网模式（滚动说明）
    SCREEN_PROVISION_SUCCESS,// 配网成功，即将重启
    SCREEN_MAIN              // 联网后主界面：时间 + RSSI + 状态
  };

  OledDisplay u8g2;

  // 输入状态
  bool wifiConnected;
  bool configMode;
  bool mqttConnected;
  bool muteActive;          // 夜间静音状态（显示静音图标）
  int rssi;
  String ssid;
  String ip;

  // 启动阶段时间戳
  unsigned long versionEndTime;   // 显示版本号结束时间
  unsigned long initEndTime;      // "正在初始化"结束时间

  // 事件时间戳
  unsigned long connectFailEndTime;
  unsigned long provisionSuccessEndTime;
  unsigned long commandStatusEndTime;
  char commandStatus[16];         // 指令执行状态（如"正在开门"）
  unsigned long connectionStatusEndTime;
  char connectionStatus[24];      // 连接事件状态（如"WiFi连接成功"/"服务器连接成功"）
  Screen eventScreen;             // 一次性事件提示（进入/退出配网等）
  unsigned long eventScreenEndTime;

  // 滚动动画状态
  int scrollPos;
  unsigned long lastScrollTime;
  String lastScrollText;

  // 网络信号图标刷新状态（每1000ms刷新一次）
  unsigned long lastRssiIconUpdate;
  const unsigned char* cachedWifiBits;

  // 渲染方法（按当前 screen 分发）
  void render(Screen s);
  void genericCenter(const char* line1, const char* line2);
  void renderStartup();
  void renderInitializing();
  void renderConnecting();
  void renderConnectFail();
  void renderGoingConfig();
  void renderLeftConfig();
  void renderProvisioning();
  void renderProvisionSuccess();
  void renderMain();

  // 工具方法
  void drawCentered(const char* text, int y);
  void drawScrolling(const char* text, int y);
  int rowY(int index);          // 根据行高映射到屏幕 y 坐标
  bool isConnectFailActive();
  bool isEventScreenActive();
};

#endif // OLED_H