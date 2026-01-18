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
};

#endif // UART_MANAGER_H