#include "heartbeat.h"
#include <time.h>
#include <ArduinoLog.h>

HeartbeatPublisher::HeartbeatPublisher(MQTTManager& mqttManager, WiFiManager& wifiManager)
  : mqttManager(mqttManager), wifiManager(wifiManager),
    lastPublishTime(0), intervalMs(MQTT_TOPIC_STATUS_HEARTBEAT_INTERVAL),
    ntpInitialized(false) {
}

void HeartbeatPublisher::initialize() {
  // 配置 NTP 服务器，GMT+8 时区（中国标准时间）
  configTime(8 * 3600, 0, "ntp.aliyun.com", "ntp.tencent.com", "ntp.ntsc.ac.cn");
  ntpInitialized = true;
  Log.notice("[heartbeat] NTP时间同步已初始化 (GMT+8)\n");
}

bool HeartbeatPublisher::isTimeSynced() {
  struct tm timeinfo;
  return getLocalTime(&timeinfo, 0);
}

String HeartbeatPublisher::getFormattedTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 0)) {
    return String("unknown");
  }
  char buffer[32];
  strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buffer);
}

String HeartbeatPublisher::buildPayload() {
  String timeStr = getFormattedTime();
  String ssid = wifiManager.getSSID();
  String ip = wifiManager.getIPAddress();
  int rssi = wifiManager.getRSSI();

  // 使用栈缓冲区构建 JSON，避免频繁堆分配导致碎片化
  char payload[256];
  snprintf(payload, sizeof(payload),
           "{\"time\":\"%s\",\"firmware_version\":\"%s\",\"rssi\":%d,\"ssid\":\"%s\",\"ip\":\"%s\"}",
           timeStr.c_str(), FIRMWARE_VERSION, rssi, ssid.c_str(), ip.c_str());

  return String(payload);
}

void HeartbeatPublisher::publishNow() {
  if (!mqttManager.isConnected()) {
    Log.warning("[heartbeat] MQTT未连接，跳过心跳发布\n");
    return;
  }

  String payload = buildPayload();
  bool success = mqttManager.publish(MQTT_TOPIC_STATUS, payload.c_str());
  if (success) {
    Log.notice("[heartbeat] 心跳已发布: %s\n", payload.c_str());
  } else {
    Log.error("[heartbeat] 心跳发布失败\n");
  }
}

void HeartbeatPublisher::loop() {
  unsigned long now = millis();
  if (now - lastPublishTime >= intervalMs) {
    lastPublishTime = now;
    publishNow();
  }
}
