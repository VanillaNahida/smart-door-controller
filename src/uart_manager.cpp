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
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(welcome, 18);
}

// 发送WiFi连接成功语音
void UARTManager::playWiFiConnected() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(wireless_network_connected, 18);
}

// 发送WiFi连接中语音
void UARTManager::playConnectingWiFi() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(connecting_wireless_network, 18);
}

// 发送WiFi连接失败语音
void UARTManager::playWiFiConnectFailed() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(connecting_network_failed, 18);
}

// 发送配网成功语音
void UARTManager::playConfigSuccess() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(connecting_sucessfully, 18);
}

// 发送服务器连接成功语音
void UARTManager::playServerConnected() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(connected_to_server, 18);
}

// 发送服务器断开连接语音
void UARTManager::playServerDisconnected() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(disconnected_from_server, 18);
}

// 发送正在重连服务器语音
void UARTManager::playReconnectingServer() {
  // 手动指定数组大小（根据voice_commands.cpp中的定义）
  sendVoiceCommand(reconnecting_to_server, 19);
}