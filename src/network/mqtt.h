#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoLog.h>

// MQTT回调函数类型
typedef void (*MQTTMessageCallback)(const char* topic, const byte* payload, unsigned int length);
typedef void (*MQTTConnectionCallback)(bool connected, const char* reason);

class MQTTManager {
public:
  MQTTManager();
  ~MQTTManager();

  // 初始化MQTT客户端
  void initialize(WiFiClient& wifiClient);

  // 连接管理
  bool connect(const char* server, uint16_t port, const char* clientId, 
               const char* username = NULL, const char* password = NULL);
  void disconnect();
  void stopConnection();
  void startConnection();
  bool isConnected();

  // 订阅发布
  bool subscribe(const char* topic, uint8_t qos = 0);
  bool unsubscribe(const char* topic);
  bool publish(const char* topic, const char* payload, bool retained = false);
  bool publish(const char* topic, const byte* payload, unsigned int length, bool retained = false);

  // 消息处理
  void setMessageCallback(MQTTMessageCallback callback);
  void loop();

  // 连接状态回调
  void setConnectionCallback(MQTTConnectionCallback callback);

  // 重连机制
  void setReconnectInterval(unsigned long interval);
  void setExponentialBackoff(bool enable);
  void handleReconnect();

  // 主题管理
  void addSubscriptionTopic(const char* topic, uint8_t qos = 0);
  void clearSubscriptionTopics();

  // 状态获取
  const char* getServer();
  uint16_t getPort();
  const char* getClientId();

private:
  PubSubClient* client;
  WiFiClient* wifiClient;
  MQTTMessageCallback messageCallback;

  // 连接参数
  char server[64];
  uint16_t port;
  char clientId[64];
  char username[64];
  char password[64];

  // 状态管理
  bool connected;
  unsigned long lastReconnectAttempt;
  unsigned long reconnectInterval;
  bool useExponentialBackoff;
  unsigned long currentBackoffInterval;
  const unsigned long MAX_BACKOFF_INTERVAL = 30000; // 最大重连间隔30秒
  const unsigned long MIN_BACKOFF_INTERVAL = 1000;  // 最小重连间隔1秒
  bool reconnectEnabled;

  // 回调函数
  MQTTConnectionCallback connectionCallback;

  // 订阅主题列表
  struct SubscriptionTopic {
    char topic[128];
    uint8_t qos;
  };
  static const int MAX_SUBSCRIPTION_TOPICS = 10;
  SubscriptionTopic subscriptionTopics[MAX_SUBSCRIPTION_TOPICS];
  int subscriptionTopicCount;

  // 内部方法
  void onMessageReceived(char* topic, byte* payload, unsigned int length);
  void onConnectionStatusChanged(bool connected, const char* reason);
  void resubscribeTopics();
  static void staticMessageCallback(char* topic, byte* payload, unsigned int length);

  // 统一连接入口：携带遗嘱消息，供 connect() 与 handleReconnect() 共同调用
  bool doConnect();
};

#endif // MQTT_MANAGER_H
