#include "uart_manager.h"

// 构造函数
UARTManager::UARTManager() : serialPort(2) { // 使用UART2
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
  // 发送命令数据到语音模块
  serialPort.write(command, length);
  
  // 添加小延迟确保数据发送完整
  delay(50);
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