#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// 固件版本号
#define FIRMWARE_VERSION      "1.0.3"  // 固件版本号

// MQTT配置
#define MQTT_SERVER_HOST      "mqtt.example.com"  // 你的MQTT服务器主机名
#define MQTT_SERVER_PORT      1883                // 你的MQTT服务器端口号，默认是1883
#define MQTT_CLIENT_ID        "smart-door-controller"  // 你的MQTT客户端ID
#define MQTT_USERNAME         "username"  // 你的MQTT用户名
#define MQTT_PASSWORD         "password"  // 你的MQTT密码，越复杂越好

// MQTT主题配置
#define MQTT_TOPIC_COMMAND    "smart-door/command"  // 订阅的MQTT命令主题
#define MQTT_TOPIC_STATUS     "smart-door/status"   // 发布的MQTT状态主题
#define MQTT_TOPIC_STATUS_HEARTBEAT_INTERVAL 1000  // MQTT状态主题心跳间隔，单位毫秒，默认1000毫秒（1秒）

// MQTT遗嘱消息配置（设备异常断开时由Broker自动发布）
#define MQTT_TOPIC_WILL       "smart-door/will"     // MQTT遗嘱消息主题
#define MQTT_WILL_QOS         1                     // 遗嘱消息QoS等级
#define MQTT_WILL_RETAINED    false                 // 遗嘱消息是否保留

// OLED显示屏配置（U8g2, SSD1306, I2C接口）
#define OLED_I2C_SDA          21                     // I2C数据引脚
#define OLED_I2C_SCL          22                     // I2C时钟引脚
#define OLED_I2C_ADDRESS      0x3C                   // I2C设备地址
#define OLED_DISPLAY_HEIGHT   32                     // 屏幕高度：0.91寸为32，0.96寸为64
#define OLED_STARTUP_DURATION 4000                   // 开机显示版本号时长(毫秒)

// GPIO引脚定义
#define GPIO_ACTION_ON_PIN    13  // 用于打开操作
#define GPIO_ACTION_OFF_PIN   12  // 用于关闭操作
#define GPIO_ACTION_STOP_PIN  14  // 用于停止操作
#define GPIO_ACTION_LOCK_PIN  27  // 用于锁门操作

// 操作持续时间（毫秒）
#define GPIO_ACTION_DURATION  600  // 状态持续时间600毫秒

/**
 * 以下信息保持默认即可，如无必要请勿修改
 */

// WiFi重连配置
#define WIFI_MAX_RETRIES      3      // WiFi最大重试次数3次
#define WIFI_CONNECT_TIMEOUT  25000  // WiFi连接超时时间25000毫秒

// 任务配置
#define WIFI_TASK_PRIORITY    2
#define WEB_SERVER_TASK_PRIORITY 1
#define MAIN_TASK_PRIORITY    3
#define TASK_STACK_SIZE      4096
#define WIFI_TASK_STACK_SIZE      4096
#define WEB_SERVER_TASK_STACK_SIZE 4096
#define MAIN_TASK_STACK_SIZE      4096

// 按键配置
#define BOOT_BUTTON_PIN       0     // 启动按钮引脚0
#define BUTTON_DEBOUNCE_TIME  50    // 按键去抖时间50毫秒

#endif // CONFIG_H