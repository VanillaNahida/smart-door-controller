#include "uart_manager.h"
#include "config/config.h"
#include "config/settings.h"
#include <ArduinoLog.h>
#include <time.h>

// 构造函数
UARTManager::UARTManager() : serialPort(2), lastMuteCheck(0), mutedCache(false), networkReady(false) { // 使用UART2
  // 构造函数不需要特别的初始化
}

// 析构函数
UARTManager::~UARTManager() {
  // 关闭串口
  serialPort.end();
}

// 初始化UART通信
void UARTManager::initialize() {
  // 配置UART2引脚（ESP32默认：TX=GPIO17, RX=GPIO16）
  // 波特率9600, 8位数据/无校验/1停止位
  serialPort.begin(9600, SERIAL_8N1, 16, 17);
}

// 发送语音命令
void UARTManager::sendVoiceCommand(uint8_t* command, size_t length) {
  // 夜间静音或启动静音时间段内不发声
  if (isNightMute() || isStartupMute()) {
    return;
  }

  // 发送命令数据到语音模块
  serialPort.write(command, length);
  
  // 添加小延迟确保数据发送完整
  delay(50);
}

// 设置联网就绪状态
void UARTManager::setNetworkReady(bool ready) {
  networkReady = ready;
  if (ready) {
    Log.notice("[uart] 已联网，解除启动时静音\n");
  }
}

// 是否处于"启动时静音"状态：启用了启动静音且尚未联网
bool UARTManager::isStartupMute() {
  return SettingsManager::getInstance().get().startupMute && !networkReady;
}

// 当前是否处于夜间静音时间段（基于NTP本地时间判断，结果做缓存以降低开销）
bool UARTManager::isNightMute() {
  const DeviceSettings& s = SettingsManager::getInstance().get();
  if (!s.nightMuteEnabled) {
    return false;
  }

  unsigned long now = millis();
  // 每10秒重新判断一次，避免频繁读取本地时间
  if (lastMuteCheck != 0 && (now - lastMuteCheck < 10000)) {
    return mutedCache;
  }
  lastMuteCheck = now;

  bool result = false;
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 0)) {   // 时间未同步时保持不静音（欢迎语等正常播放）
    int cur = timeinfo.tm_hour * 60 + timeinfo.tm_min;
    int start = s.nightMuteStartHour * 60 + s.nightMuteStartMin;
    int end = s.nightMuteEndHour * 60 + s.nightMuteEndMin;
    // 跨天(如22:00~次日7:00)与同日两种窗口统一处理
    result = (start < end) ? (cur >= start && cur < end)
                           : (cur >= start || cur < end);
  }
  mutedCache = result;
  return result;
}

// 发送欢迎语
void UARTManager::playWelcome() {
  sendVoiceCommand(welcome, 18);
}

// 发送WiFi连接成功语音
void UARTManager::playWiFiConnected() {
  sendVoiceCommand(wireless_network_connected, 18);
}

// 发送联网中，请稍后语音
void UARTManager::playConnectingWiFi1() {
  sendVoiceCommand(connecting_wireless_network, 18);
}

// 发送WiFi连接中语音
void UARTManager::playConnectingWiFi2() {
  sendVoiceCommand(connecting_wireless_network, 18);
}

// 发送WiFi连接失败语音
void UARTManager::playWiFiConnectFailed() {
  sendVoiceCommand(connecting_network_failed, 19);
}

// 发送配网成功语音
void UARTManager::playConfigSuccess() {
  sendVoiceCommand(connecting_sucessfully, 18);
}

// 发送服务器连接成功语音
void UARTManager::playServerConnected() {
  sendVoiceCommand(connected_to_server, 18);
}

// 发送服务器断开连接语音
void UARTManager::playServerDisconnected() {
  sendVoiceCommand(disconnected_from_server, 18);
}

// 发送正在重连服务器语音
void UARTManager::playReconnectingServer() {
  sendVoiceCommand(reconnecting_to_server, 19);
}

// 发送正在进入配网模式语音
void UARTManager::playEnteringConfigMode() {
  sendVoiceCommand(entering_config_mode, 19);
}

// 发送已进入配网模式语音
void UARTManager::playConfigModeEntered() {
  sendVoiceCommand(config_mode_entered, 19);
}

// 发送连接成功，设备即将重启语音
void UARTManager::playConnectedDeviceRestarting() {
  sendVoiceCommand(connected_device_restarting, 19);
}

// 发送手动进入配网模式语音
void UARTManager::playManualConfigMode() {
  sendVoiceCommand(manual_config_mode, 19);
}

// 发送退出配网模式语音
void UARTManager::playExitConfigMode() {
  sendVoiceCommand(exit_config_mode, 19);
}

// 发送网络连接失败语音
void UARTManager::playConnectingNetworkFailed() {
  sendVoiceCommand(connecting_network_failed, 19);
}

// 发送无法连接到服务器提示语音
void UARTManager::playConnectingNetworkFailedPrompt() {
  sendVoiceCommand(connecting_network_failed_prompt, 19);
}

// 发送已发送开门指令语音
void UARTManager::playDoorOpenCommandSent() {
  sendVoiceCommand(door_open_command_sent, 19);
}

// 发送已发送关门指令语音
void UARTManager::playDoorCloseCommandSent() {
  sendVoiceCommand(door_close_command_sent, 19);
}

// 发送已发送停止指令语音
void UARTManager::playDoorStopCommandSent() {
  sendVoiceCommand(door_stop_command_sent, 19);
}

// 发送已发送锁门指令语音
void UARTManager::playDoorLockCommandSent() {
  sendVoiceCommand(door_lock_command_sent, 19);
}