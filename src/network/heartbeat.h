#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include <Arduino.h>
#include "network/mqtt.h"
#include "network/wifi_manager.h"
#include "config/config.h"

// 心跳发布器：周期性地向 MQTT_TOPIC_STATUS 发布设备状态 JSON
class HeartbeatPublisher {
public:
  HeartbeatPublisher(MQTTManager& mqttManager, WiFiManager& wifiManager);

  // 初始化 NTP 网络时间同步
  void initialize();

  // 心跳主循环，按 MQTT_TOPIC_STATUS_HEARTBEAT_INTERVAL 间隔自动发布
  void loop();

  // 立即发布一次心跳
  void publishNow();

  // 网络时间是否已同步
  bool isTimeSynced();

private:
  MQTTManager& mqttManager;
  WiFiManager& wifiManager;
  unsigned long lastPublishTime;
  unsigned long intervalMs;
  bool ntpInitialized;

  // 构建心跳 JSON payload
  String buildPayload();

  // 获取格式化的当前时间字符串（yyyy-MM-dd HH:mm:ss），未同步时返回 "unknown"
  String getFormattedTime();
};

#endif // HEARTBEAT_H
