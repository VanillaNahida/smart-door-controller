# 智能门锁控制器

基于ESP32的智能门锁控制系统，支持MQTT远程控制、WiFi配网、语音提示等功能。

## 功能特性

- 🔐 MQTT远程控制门锁开关
- 🌐 WiFi配网与配置管理
- 🎵 语音提示反馈
- ⚡ FreeRTOS多任务管理
- 🔌 GPIO控制门锁动作

## 硬件要求

- ESP32开发板（uPesy WROOM）
- 射频模块
- 语音模块（UART通信）
- WiFi网络

## 快速开始

### 编译上传

```bash
pio run
pio run --target upload
```

### 监控串口

```bash
pio device monitor
```

## 配置说明

首次运行时，设备会进入配网模式：

1. 连接设备热点
2. 访问Web配置页面
3. 配置WiFi和MQTT服务器信息

配置文件位置：`src/config/config.temple.h`  
请将其复制并重命名为 `config.h` ，按照文件内注解进行MQTT服务器的配置和订阅主题信息

## MQTT主题

- 命令主题：`smart-door/command`
- 状态主题：`smart-door/status`

## 项目结构

```
src/
├── main.cpp              # 主程序入口
├── config/               # 配置文件
├── core/                 # 核心任务管理
├── hardware/             # 硬件驱动（GPIO、UART）
├── network/              # 网络模块（WiFi、MQTT、Web）
└── audio/                # 语音控制
```

## 开发环境

- PlatformIO