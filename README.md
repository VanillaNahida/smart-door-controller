# Smart Door Controller
基于ESP32的智能门控系统，支持WiFi连接、MQTT远程控制和语音提示功能。

![Smart Door Controller](https://socialify.git.ci/VanillaNahida/smart-door-controller/image?description=1&font=KoHo&forks=1&issues=1&language=1&name=1&owner=1&pattern=Circuit%20Board&pulls=1&stargazers=1&theme=Auto)

<div align="center">
  
  [![GitHub license](https://img.shields.io/github/license/VanillaNahida/smart-door-controller?style=flat-square)](https://github.com/VanillaNahida/smart-door-controller/blob/main/LICENSE)
  [![GitHub stars](https://img.shields.io/github/stars/VanillaNahida/smart-door-controller?style=flat-square)](https://github.com/VanillaNahida/smart-door-controller/stargazers)
  [![GitHub forks](https://img.shields.io/github/forks/VanillaNahida/smart-door-controller?style=flat-square)](https://github.com/VanillaNahida/smart-door-controller/network)
  [![GitHub issues](https://img.shields.io/github/issues/VanillaNahida/smart-door-controller?style=flat-square)](https://github.com/VanillaNahida/smart-door-controller/issues)
  [![PlatformIO](https://img.shields.io/badge/Platform-ESP32-blue.svg?style=flat-square)](https://platformio.org/)
  [![Framework](https://img.shields.io/badge/Framework-Arduino-brightgreen.svg?style=flat-square)](https://www.arduino.cc/)
  
</div>

# TODO

- [ ] 支持Web配置MQTT连接信息
- [ ] 支持多个WiFi自动切换
- [ ] 实现网络状态和门锁状态上报

# 功能特性

- ✅ **WiFi自动连接** - 支持保存WiFi凭证，自动重连
- ✅ **Web配网模式** - 通过WebUI可视化配置WiFi网络
- ✅ **MQTT远程控制** - 使用MQTT协议远程控制门锁
- ✅ **语音提示** - 操作状态语音反馈
- ✅ **GPIO控制** - 支持多种门锁操作（开门、关门、停止、锁门）
- ✅ **Boot按键切换** - 通过Boot按键切换配网模式

# 硬件要求

- ESP32开发板（uPesy ESP32 Wroom DevKit）
- 门锁控制模块
- 语音提示模块（通过UART连接）
- 电源适配器

# 快速开始

## 1. 环境配置

请确保已安装VSCode并安装了PlatformIO扩展：

## 2. 编辑配置文件

项目配置文件位于 `src/config/config.h`，主要配置项包括：

### MQTT配置
```cpp
#define MQTT_SERVER_HOST      "mqtt.example.com"  // MQTT服务器地址
#define MQTT_SERVER_PORT      1883                // MQTT服务器端口
#define MQTT_CLIENT_ID        "smart-door-controller"  // 客户端ID
#define MQTT_USERNAME         "username"          // MQTT用户名
#define MQTT_PASSWORD         "password"          // MQTT密码
```

### GPIO引脚配置

默认输出为高电平，如有输出低电平需求请修改`gpio.cpp`

```cpp
#define GPIO_ACTION_ON_PIN    13  // 开门操作引脚
#define GPIO_ACTION_OFF_PIN   12  // 关门操作引脚
#define GPIO_ACTION_STOP_PIN  14  // 停止操作引脚
#define GPIO_ACTION_LOCK_PIN  27  // 锁门操作引脚
#define GPIO_ACTION_DURATION  600  // 操作持续时间（毫秒）
```

### WiFi配置
```cpp
#define WIFI_MAX_RETRIES      3      // WiFi最大重试次数
#define WIFI_CONNECT_TIMEOUT  25000  // WiFi连接超时时间（毫秒）
```

## 3. 编译和烧录

```bash
# 编译项目
pio run

# 烧录到设备
pio run --target upload

# 监视串口输出
pio device monitor
```

# 使用说明

## WiFi连接

1. **自动连接**：设备启动后会自动尝试连接已保存的WiFi网络
2. **配网模式**：如果无法连接WiFi，设备会进入配网模式
3. **手动切换**：按下Boot按键可手动进入/退出配网模式

## MQTT命令格式

设备订阅 `smart-door/command` 主题，支持以下JSON格式的命令：

### 基本命令格式
```json
{
  "action": "on",
  "timestamp": 1640995200
}
```

### 支持的操作

| 操作 | 命令 | 说明 |
|------|------|------|
| 开门 | `{"action": "on"}` | 执行开门操作 |
| 关门 | `{"action": "off"}` | 执行关门操作 |
| 停止 | `{"action": "stop"}` | 停止当前操作 |
| 锁门 | `{"action": "lock"}` | 执行锁门操作 |

### 响应消息

设备会向 `smart-door/status` 主题发布状态信息：

```json
{
  "status": "success",
  "action": "on",
  "timestamp": 1640995200
}
```

## 语音提示

设备会根据操作状态播放相应的语音提示：
- 网络连接成功
- 服务器连接成功/断开
- 门锁操作指令已发送
- 配网模式进入/退出

# 项目结构

```
src/
├── config/
│   └── config.h          # 配置文件
├── core/
│   ├── task_manager.h    # 任务管理器
│   └── task_manager.cpp
├── hardware/
│   ├── gpio.h           # GPIO控制
│   ├── gpio.cpp
│   ├── uart_manager.h   # UART管理器
│   └── uart_manager.cpp
├── network/
│   ├── wifi_manager.h   # WiFi管理器
│   ├── wifi_manager.cpp
│   ├── web_config.h     # Web配置
│   ├── web_config.cpp
│   ├── mqtt.h          # MQTT客户端
│   └── mqtt.cpp
└── main.cpp            # 主程序
```

# 开发说明

## 任务优先级

系统使用FreeRTOS任务管理，优先级配置：
- **主任务**：优先级3，处理系统状态和按键检测
- **WiFi任务**：优先级2，管理网络连接
- **Web服务器任务**：优先级1，处理配网界面

## 扩展功能

如需添加新功能，可参考现有模块结构：
1. 在 `config.h` 中添加配置项
2. 创建相应的硬件/网络模块
3. 在 `task_manager` 中集成新功能

# 故障排除

## 常见问题

1. **无法连接WiFi**
   - 检查WiFi信号强度
   - 确认密码正确
   - 重启设备进入配网模式

2. **MQTT连接失败**
   - 检查MQTT服务器地址和端口
   - 确认用户名密码正确
   - 检查网络连接状态

3. **GPIO控制无效**
   - 检查引脚定义是否正确
   - 确认硬件连接正常
   - 检查电源供应

## 调试信息

设备会通过串口输出详细的调试信息，波特率：115200

# 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情

# 贡献

欢迎提交Issue和Pull Request来改进项目！

# 联系方式

- GitHub: [https://github.com/VanillaNahida/smart-door-controller](https://github.com/VanillaNahida/smart-door-controller)
- 问题反馈: [Issues](https://github.com/VanillaNahida/smart-door-controller/issues)