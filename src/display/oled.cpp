#include "oled.h"
#include "network/wifi_manager.h"
#include "display/wifi_icons.h"
#include "display/mute_icon.h"
#include <ArduinoLog.h>
#include <time.h>

// 中文字体：文泉驿 12px，覆盖 GB2312 常用简体字与全角标点
static const uint8_t* CHINESE_FONT = u8g2_font_wqy12_t_gb2312;

// 配网滚动提示文本
#define AP_PROVISION_PROMPT "请连接热点\"智能门控制器\"，然后打开浏览器访问 http://192.168.4.1 完成配网."

// 显示时序参数
#define OLED_INIT_MS           3000  // "正在初始化"提示持续时长(毫秒)
#define OLED_CONN_EVENT_MS     3000  // "WiFi/服务器连接成功"提示持续时长(毫秒)
#define OLED_CONN_DISCONNECT_PERSIST_MS 0x7FFFFFFF // "连接已断开"显示时长(近似永久，直到重连被覆盖)
#define OLED_EVENT_SCREEN_MS   4000  // 进入/退出配网模式提示持续时长(毫秒)

// 滚动动画参数
#define OLED_SCROLL_STEP_MS    25   // 每步滚动间隔(毫秒)
#define OLED_SCROLL_GAP        24   // 文本首尾衔接的空白间隙(像素)
#define OLED_CONNECT_FAIL_MS   4000 // 连接失败提示持续时长(毫秒)
#define OLED_PROVISION_SUCCESS_MS 3000 // 配网成功提示持续时长(毫秒)
#define OLED_RENDER_INTERVAL_MS 25  // 渲染帧间隔(毫秒)
#define RSSI_ICON_REFRESH_MS   1000 // 网络信号图标刷新间隔(毫秒)

OLEDManager::OLEDManager()
  : u8g2(U8G2_R0, U8X8_PIN_NONE),
    wifiConnected(false), configMode(false), mqttConnected(false),
    muteActive(false), rssi(0), versionEndTime(0), initEndTime(0),
    connectFailEndTime(0), provisionSuccessEndTime(0),
    commandStatusEndTime(0), connectionStatusEndTime(0),
    eventScreen(SCREEN_STARTUP), eventScreenEndTime(0),
    scrollPos(0), lastScrollTime(0),
    lastRssiIconUpdate(0), cachedWifiBits(wifi_0_bars_bits) {
  commandStatus[0] = '\0';
  connectionStatus[0] = '\0';
}

OLEDManager::~OLEDManager() {
}

OLEDManager& OLEDManager::getInstance() {
  static OLEDManager instance;
  return instance;
}

bool OLEDManager::begin() {
  // 设置 I2C 引脚并初始化
  Wire.begin(OLED_I2C_SDA, OLED_I2C_SCL);

  u8g2.begin();
  u8g2.setFont(CHINESE_FONT);
  u8g2.setFontPosTop(); // 使用字体上缘作为参考点，便于行定位
  u8g2.setFontDirection(0);

  // 记录启动阶段时间：先显示版本号，随后显示"正在初始化"
  versionEndTime = millis() + OLED_STARTUP_DURATION;
  initEndTime = versionEndTime + OLED_INIT_MS;

  // 开机立即渲染版本号画面（在欢迎语音播放期间保持显示）
  render(SCREEN_STARTUP);

  Log.notice("[oled] OLED 初始化完成 (SDA=%d, SCL=%d, 高%dpx)\n",
             OLED_I2C_SDA, OLED_I2C_SCL, OLED_DISPLAY_HEIGHT);
  return true;
}

// 工具：根据 FontPosTop 下的行号映射 y 坐标
int OLEDManager::rowY(int index) {
#if OLED_DISPLAY_HEIGHT == 64
  static const int ys[] = {6, 20, 34, 48};
#else
  static const int ys[] = {4, 17};
#endif
  int n = sizeof(ys) / sizeof(ys[0]);
  if (index >= n) index = n - 1;
  if (index < 0) index = 0;
  return ys[index];
}

void OLEDManager::drawCentered(const char* text, int y) {
  int x = (u8g2.getDisplayWidth() - u8g2.getUTF8Width(text)) / 2;
  if (x < 0) x = 0;
  u8g2.drawUTF8(x, y, text);
}

void OLEDManager::drawScrolling(const char* text, int y) {
  int fullWidth = u8g2.getDisplayWidth();
  int textWidth = u8g2.getUTF8Width(text);

  // 文本未超宽（字符数未达到需滚动程度）时左对齐静止显示，无需滚动
  if (textWidth <= fullWidth) {
    u8g2.drawUTF8(0, y, text);
    return;
  }

  // 文本变化时重置滚动位置
  if (lastScrollText != String(text)) {
    lastScrollText = String(text);
    scrollPos = 0;
    lastScrollTime = 0;
  }

  // 更新滚动进度：内容从右侧进入，整体向左移动，最后从左侧退出并循环
  unsigned long now = millis();
  if (now - lastScrollTime >= OLED_SCROLL_STEP_MS) {
    lastScrollTime = now;
    scrollPos += 2;   // 每步2像素，加快滚动速度
    int maxScroll = textWidth + OLED_SCROLL_GAP;
    if (scrollPos > maxScroll) {
      scrollPos = 0;
    }
  }

  int x = fullWidth - scrollPos;
  u8g2.drawUTF8(x, y, text);
}

bool OLEDManager::isConnectFailActive() {
  return (millis() < connectFailEndTime);
}

bool OLEDManager::isEventScreenActive() {
  return (millis() < eventScreenEndTime);
}

// 居中单屏通用渲染：line1 为主行，line2 为空则忽略
void OLEDManager::genericCenter(const char* line1, const char* line2) {
  u8g2.firstPage();
  do {
    drawCentered(line1, rowY(0));
    if (line2 && line2[0] != '\0') {
      drawCentered(line2, rowY(1));
    }
  } while (u8g2.nextPage());
}

// 启动界面：标题 + 第二行（在欢迎语音期间显示）
// 启动时长拆成两半：先显示"作者：VanillaNahida 香草味的纳西妲喵"，后一半显示"版本号：xxx"
// 第二行文本过宽时自动滚动，否则居中显示
void OLEDManager::renderStartup() {
  char line2[80];
  unsigned long startTime = versionEndTime - OLED_STARTUP_DURATION;
  bool firstHalf = (millis() - startTime) < (OLED_STARTUP_DURATION / 2);
  if (firstHalf) {
    snprintf(line2, sizeof(line2), "%s", "作者:香草味的纳西妲喵");
  } else {
    snprintf(line2, sizeof(line2), "版本号：%s", FIRMWARE_VERSION);
  }

  u8g2.firstPage();
  do {
    drawCentered("智能门锁控制器", rowY(0));
    // 第二行：过宽时滚动，否则居中
    if (u8g2.getUTF8Width(line2) > u8g2.getDisplayWidth()) {
      drawScrolling(line2, rowY(1));
    } else {
      drawCentered(line2, rowY(1));
    }
  } while (u8g2.nextPage());
}

// 正在初始化
void OLEDManager::renderInitializing() {
  genericCenter("正在初始化...", NULL);
}

// 正在连接 WiFi
void OLEDManager::renderConnecting() {
  u8g2.firstPage();
  do {
    drawCentered("正在连接WiFi", rowY(0));
    if (ssid.isEmpty()) {
      drawCentered("请稍候...", rowY(1));
    } else {
      String target = "目标: " + ssid;
      drawScrolling(target.c_str(), rowY(1));
    }
  } while (u8g2.nextPage());
}

// 连接失败
void OLEDManager::renderConnectFail() {
  genericCenter("连接失败", "请检查密码并重试");
}

// 正在进入配网模式
void OLEDManager::renderGoingConfig() {
  genericCenter("正在进入配网模式...", NULL);
}

// 已退出配网模式
void OLEDManager::renderLeftConfig() {
  genericCenter("已退出配网模式", "正在重连...");
}

// 配网成功，即将重启
void OLEDManager::renderProvisionSuccess() {
  genericCenter("连接成功", "设备即将重启...");
}

// 配网模式：首行显示"配网模式"，其余行为滚动说明
void OLEDManager::renderProvisioning() {
  u8g2.firstPage();
  do {
#if OLED_DISPLAY_HEIGHT == 64
    drawCentered("配网模式", rowY(0));
    drawCentered("IP: 192.168.4.1", rowY(1));
    drawScrolling(AP_PROVISION_PROMPT, rowY(2));
#else
    drawCentered("配网模式", rowY(0));
    drawScrolling(AP_PROVISION_PROMPT, rowY(1));
#endif
  } while (u8g2.nextPage());
}

// 联网后主界面：时间(RSSI) + 状态
void OLEDManager::renderMain() {
  // 时间字符串：未同步时显示占位符
  char timeStr[16] = "--:--:--";
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 0)) {
    strftime(timeStr, sizeof(timeStr), "%H:%M:%S", &timeinfo);
  }

  // RSSI：根据信号强度选择 WiFi 信号格图标，每1000ms刷新一次（避免频繁变化）
  unsigned long now = millis();
  if (now - lastRssiIconUpdate >= RSSI_ICON_REFRESH_MS) {
    lastRssiIconUpdate = now;
    cachedWifiBits = wifi_icon_bits_for(rssi, wifiConnected);
  }
  const unsigned char* wifiBits = cachedWifiBits;
  const int wifiIconX = u8g2.getDisplayWidth() - wifi_0_bars_width;
  const int wifiIconY = rowY(0);
  // 静音图标显示在 WiFi 信号图标的左侧
  const int muteIconX = wifiIconX - mute_icon_width;

  // 状态文本优先级：指令执行 > 连接事件 > 待命/网络已连接/连接失败
  char status[32];
  if (commandStatus[0] != '\0' && now < commandStatusEndTime) {
    strncpy(status, commandStatus, sizeof(status) - 1);
  } else if (connectionStatus[0] != '\0' && now < connectionStatusEndTime) {
    strncpy(status, connectionStatus, sizeof(status) - 1);
  } else if (wifiConnected && mqttConnected) {
    strncpy(status, "待命中", sizeof(status) - 1);
  } else if (wifiConnected) {
    strncpy(status, "网络已连接", sizeof(status) - 1);
  } else {
    strncpy(status, "连接失败", sizeof(status) - 1);
  }
  status[sizeof(status) - 1] = '\0';

  u8g2.firstPage();
  do {
    // 第一行：左时间、右 WiFi 信号图标（夜间静音时在信号图标左侧再画静音图标）
    u8g2.drawUTF8(0, rowY(0), timeStr);
    if (muteActive) {
      // 使用图标2：静音图标在 WiFi 信号标的左侧
      u8g2.drawXBMP(muteIconX, rowY(0), mute_icon_alt_width, mute_icon_alt_height, mute_icon_alt_bits);
    }
    u8g2.drawXBMP(wifiIconX, wifiIconY, wifi_0_bars_width, wifi_0_bars_height, wifiBits);

    // 第二行：当前状态（过长则滚动）
    drawScrolling(status, rowY(1));

#if OLED_DISPLAY_HEIGHT == 64
    // 额外行：MQTT 状态与 IP
    drawCentered(mqttConnected ? "MQTT: 已连接" : "MQTT: 未连接", rowY(2));
    if (!ip.isEmpty()) {
      drawScrolling(ip.c_str(), rowY(3));
    } else {
      drawScrolling(ssid.c_str(), rowY(3));
    }
#endif
  } while (u8g2.nextPage());
}

void OLEDManager::render(Screen s) {
  switch (s) {
    case SCREEN_STARTUP:            renderStartup();       break;
    case SCREEN_INITIALIZING:       renderInitializing();  break;
    case SCREEN_CONNECTING:         renderConnecting();    break;
    case SCREEN_CONNECT_FAIL:       renderConnectFail();   break;
    case SCREEN_GOING_CONFIG:       renderGoingConfig();   break;
    case SCREEN_LEFT_CONFIG:        renderLeftConfig();    break;
    case SCREEN_PROVISIONING:       renderProvisioning();  break;
    case SCREEN_PROVISION_SUCCESS:  renderProvisionSuccess(); break;
    case SCREEN_MAIN:               renderMain();          break;
    default:                        renderMain();          break;
  }
}

void OLEDManager::feed(bool wifiConnected, bool configMode, bool mqttConnected,
                       int rssi, const char* ssid, const char* ip) {
  this->wifiConnected = wifiConnected;
  this->configMode = configMode;
  this->mqttConnected = mqttConnected;
  this->rssi = rssi;
  this->ssid = ssid;
  this->ip = ip;
}

void OLEDManager::setMute(bool active) {
  this->muteActive = active;
}

void OLEDManager::notifyConnectFailed() {
  connectFailEndTime = millis() + OLED_CONNECT_FAIL_MS;
}

void OLEDManager::notifyProvisionSuccess() {
  provisionSuccessEndTime = millis() + OLED_PROVISION_SUCCESS_MS;
}

void OLEDManager::notifyEnteringConfig() {
  eventScreen = SCREEN_GOING_CONFIG;
  eventScreenEndTime = millis() + OLED_EVENT_SCREEN_MS;
}

void OLEDManager::notifyExitedConfig() {
  eventScreen = SCREEN_LEFT_CONFIG;
  eventScreenEndTime = millis() + OLED_EVENT_SCREEN_MS;
}

void OLEDManager::notifyWiFiConnected() {
  strncpy(connectionStatus, "WiFi连接成功", sizeof(connectionStatus) - 1);
  connectionStatus[sizeof(connectionStatus) - 1] = '\0';
  connectionStatusEndTime = millis() + OLED_CONN_EVENT_MS;
}

void OLEDManager::notifyServerConnected() {
  strncpy(connectionStatus, "服务器连接成功", sizeof(connectionStatus) - 1);
  connectionStatus[sizeof(connectionStatus) - 1] = '\0';
  connectionStatusEndTime = millis() + OLED_CONN_EVENT_MS;
}

void OLEDManager::notifyServerDisconnected() {
  strncpy(connectionStatus, "连接已断开", sizeof(connectionStatus) - 1);
  connectionStatus[sizeof(connectionStatus) - 1] = '\0';
  // 使用较长的持续时长，连接意外断开时持续显示，直到重连成功被覆盖
  connectionStatusEndTime = millis() + OLED_CONN_DISCONNECT_PERSIST_MS;
}

void OLEDManager::notifyCommandExecuting(const char* action) {
  const char* text = "正在动作";
  if (strcmp(action, "on") == 0) {
    text = "正在开门";
  } else if (strcmp(action, "off") == 0) {
    text = "正在关门";
  } else if (strcmp(action, "stop") == 0) {
    text = "正在停止";
  } else if (strcmp(action, "lock") == 0) {
    text = "正在上锁";
  }
  strncpy(commandStatus, text, sizeof(commandStatus) - 1);
  commandStatus[sizeof(commandStatus) - 1] = '\0';
  // 指令执行状态持续 GPIO 动作时长后回到待命
  commandStatusEndTime = millis() + GPIO_ACTION_DURATION + 300;
}

void OLEDManager::update() {
  unsigned long now = millis();

  // 选择显示模式
  Screen s;
  if (now < versionEndTime) {
    // 欢迎语音期间仍保持显示版本号
    s = SCREEN_STARTUP;
  } else if (now < initEndTime) {
    s = SCREEN_INITIALIZING;
  } else if (isEventScreenActive() && eventScreen == SCREEN_GOING_CONFIG) {
    s = SCREEN_GOING_CONFIG;
  } else if (configMode) {
    // 配网成功提示优先于普通配网界面
    if (now < provisionSuccessEndTime) {
      s = SCREEN_PROVISION_SUCCESS;
    } else {
      s = SCREEN_PROVISIONING;
    }
  } else if (isEventScreenActive() && eventScreen == SCREEN_LEFT_CONFIG) {
    s = SCREEN_LEFT_CONFIG;
  } else if (isConnectFailActive()) {
    s = SCREEN_CONNECT_FAIL;
  } else if (wifiConnected) {
    s = SCREEN_MAIN;
  } else {
    s = SCREEN_CONNECTING;
  }

  static Screen lastScreen = SCREEN_STARTUP;
  static unsigned long lastRender = 0;

  // 仅在模式变化或滚动间隔到时才刷新
  if (s != lastScreen || now - lastRender >= OLED_RENDER_INTERVAL_MS) {
    lastRender = now;
    lastScreen = s;
    render(s);
  }
}