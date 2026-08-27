#ifndef UART_MANAGER_H
#define UART_MANAGER_H

#include <HardwareSerial.h>
#include "audio/voice_commands.h"

class UARTManager {
public:
  // 构造函数
  UARTManager();
  
  // 析构函数
  ~UARTManager();
  
  // 初始化UART通信
  void initialize();
  
  // 发送语音命令
  void sendVoiceCommand(uint8_t* command, size_t length);

  // 当前是否处于夜间静音时间段（此时语音模块不发声）
  bool isNightMute();

  // 当前是否处于"启动时静音"状态（启用了启动静音且尚未联网）
  bool isStartupMute();

  // 设置联网就绪状态：联网成功后调用，一次性解除"启动时静音"
  void setNetworkReady(bool ready);
  
  // 发送欢迎语
  void playWelcome();
  
  // 发送WiFi连接成功语音
  void playWiFiConnected();
  
  // 发送联网中，请稍后语音
  void playConnectingWiFi1();
  
  // 发送WiFi连接中语音
  void playConnectingWiFi2();
  
  // 发送WiFi连接失败语音
  void playWiFiConnectFailed();
  
  // 发送配网成功语音
  void playConfigSuccess();
  
  // 发送服务器连接成功语音
  void playServerConnected();
  
  // 发送服务器断开连接语音
  void playServerDisconnected();
  
  // 发送正在重连服务器语音
  void playReconnectingServer();
  
  // 发送正在进入配网模式语音
  void playEnteringConfigMode();
  
  // 发送已进入配网模式语音
  void playConfigModeEntered();
  
  // 发送连接成功，设备即将重启语音
  void playConnectedDeviceRestarting();

  // 发送手动进入配网模式语音
  void playManualConfigMode();

  // 发送退出配网模式语音
  void playExitConfigMode();

  // 发送网络连接失败语音
  void playConnectingNetworkFailed();

  // 发送无法连接到服务器提示语音
  void playConnectingNetworkFailedPrompt();

  // 发送已发送开门指令语音
  void playDoorOpenCommandSent();

  // 发送已发送关门指令语音
  void playDoorCloseCommandSent();

  // 发送已发送停止指令语音
  void playDoorStopCommandSent();

  // 发送已发送锁门指令语音
  void playDoorLockCommandSent();

private:
  // UART串口对象
  HardwareSerial serialPort;
  unsigned long lastMuteCheck;  // 上次夜间静音判断时间戳
  bool mutedCache;              // 夜间静音结果的缓存
  bool networkReady;    // 是否已联网（解除启动时静音）
};

#endif // UART_MANAGER_H