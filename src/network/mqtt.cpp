#include "mqtt.h"
#include "config/config.h"

// 全局MQTTManager实例指针，用于静态回调函数
static MQTTManager* globalMqttManager = NULL;

MQTTManager::MQTTManager() : client(NULL), wifiClient(NULL), messageCallback(NULL),
                             connectionCallback(NULL), connected(false), lastReconnectAttempt(0), 
                             reconnectInterval(5000), useExponentialBackoff(true), 
                             currentBackoffInterval(MIN_BACKOFF_INTERVAL), 
                             subscriptionTopicCount(0), reconnectEnabled(true) {
  // 保存全局实例指针
  globalMqttManager = this;
  
  // 初始化成员变量
  server[0] = '\0';
  port = 1883;
  clientId[0] = '\0';
  username[0] = '\0';
  password[0] = '\0';
  
  // 初始化订阅主题列表
  clearSubscriptionTopics();
}

MQTTManager::~MQTTManager() {
  disconnect();
  if (client) {
    delete client;
    client = NULL;
  }
}

void MQTTManager::initialize(WiFiClient& wifiClient) {
  this->wifiClient = &wifiClient;
  
  if (!client) {
    client = new PubSubClient(wifiClient);
    // 增加MQTT客户端的缓冲区大小，防止消息被截断
    client->setBufferSize(512);
    client->setCallback(staticMessageCallback);
  }
  
  Log.notice("[mqtt] MQTT客户端初始化完成\n");
}

bool MQTTManager::connect(const char* server, uint16_t port, const char* clientId, 
                         const char* username, const char* password) {
  if (!client || !wifiClient) {
    Log.error("[mqtt] MQTT客户端未初始化\n");
    return false;
  }

  // 保存连接参数
  strncpy(this->server, server, sizeof(this->server) - 1);
  this->port = port;
  strncpy(this->clientId, clientId, sizeof(this->clientId) - 1);
  
  if (username) {
    strncpy(this->username, username, sizeof(this->username) - 1);
  } else {
    this->username[0] = '\0';
  }
  
  if (password) {
    strncpy(this->password, password, sizeof(this->password) - 1);
  } else {
    this->password[0] = '\0';
  }

  // 设置服务器地址和端口
  client->setServer(server, port);
  
  Log.notice("[mqtt] 正在连接到MQTT服务器: %s:%d\n", server, port);
  
  // 通过统一入口连接（携带遗嘱消息）
  bool result = doConnect();
  
  if (result) {
    Log.notice("[mqtt] MQTT连接成功！\n");

    connected = true;
    lastReconnectAttempt = 0;
    currentBackoffInterval = MIN_BACKOFF_INTERVAL; // 重置退避间隔
    onConnectionStatusChanged(true, "连接成功");
    resubscribeTopics(); // 订阅所有主题
  } else {
    Log.error("[mqtt] MQTT连接失败，错误代码: %d\n", client->state());
    connected = false;
    
    // 指数退避
    if (useExponentialBackoff) {
      currentBackoffInterval *= 2;
      if (currentBackoffInterval > MAX_BACKOFF_INTERVAL) {
        currentBackoffInterval = MAX_BACKOFF_INTERVAL;
      }
      Log.notice("[mqtt] 下次重连间隔将增加到: %lu ms\n", currentBackoffInterval);
    }
    
    char reason[64];
    sprintf(reason, "连接失败，错误代码: %d", client->state());
    onConnectionStatusChanged(false, reason);
  }
  
  return result;
}

void MQTTManager::disconnect() {
  if (client && client->connected()) {
    client->disconnect();
    Log.notice("[mqtt] MQTT连接已断开\n");
  }
  connected = false;
}

void MQTTManager::stopConnection() {
  if (client && client->connected()) {
    client->disconnect();
    Log.notice("[mqtt] MQTT连接已断开\n");
  }
  connected = false;
  reconnectEnabled = false; // 停止重连任务
  Log.notice("[mqtt] MQTT重连任务已停止\n");
}

void MQTTManager::startConnection() {
  reconnectEnabled = true; // 开启重连任务
  lastReconnectAttempt = 0; // 重置重连计时器
  currentBackoffInterval = MIN_BACKOFF_INTERVAL; // 重置退避间隔
  Log.notice("[mqtt] MQTT重连任务已开启\n");
}

bool MQTTManager::isConnected() {
  if (client) {
    connected = client->connected();
  }
  return connected;
}

bool MQTTManager::subscribe(const char* topic, uint8_t qos) {
  if (!client || !client->connected()) {
    Log.error("[mqtt] MQTT未连接，无法订阅主题: %s\n", topic);
    return false;
  }
  
  bool result = client->subscribe(topic, qos);
  if (result) {
    Log.notice("[mqtt] 成功订阅主题: %s (QoS: %d)\n", topic, qos);
  } else {
    Log.error("[mqtt] 订阅主题失败: %s\n", topic);
  }
  
  return result;
}

bool MQTTManager::unsubscribe(const char* topic) {
  if (!client || !client->connected()) {
    Log.error("[mqtt] MQTT未连接，无法取消订阅主题: %s\n", topic);
    return false;
  }
  
  bool result = client->unsubscribe(topic);
  if (result) {
    Log.notice("[mqtt] 成功取消订阅主题: %s\n", topic);
  } else {
    Log.error("[mqtt] 取消订阅主题失败: %s\n", topic);
  }
  
  return result;
}

bool MQTTManager::publish(const char* topic, const char* payload, bool retained) {
  if (!client || !client->connected()) {
    Log.error("[mqtt] MQTT未连接，无法发布消息到主题: %s\n", topic);
    return false;
  }
  
  bool result = client->publish(topic, payload, retained);
  if (result) {
    Log.notice("[mqtt] 成功发布消息到主题: %s\n", topic);
  } else {
    Log.error("[mqtt] 发布消息失败: %s\n", topic);
  }
  
  return result;
}

bool MQTTManager::publish(const char* topic, const byte* payload, unsigned int length, bool retained) {
  if (!client || !client->connected()) {
    Log.error("[mqtt] MQTT未连接，无法发布消息到主题: %s\n", topic);
    return false;
  }
  
  bool result = client->publish(topic, payload, length, retained);
  if (result) {
    Log.notice("[mqtt] 成功发布消息到主题: %s (长度: %d)\n", topic, length);
  } else {
    Log.error("[mqtt] 发布消息失败: %s\n", topic);
  }
  
  return result;
}

void MQTTManager::setMessageCallback(MQTTMessageCallback callback) {
  this->messageCallback = callback;
  Log.notice("[mqtt] MQTT消息回调函数已设置\n");
}

void MQTTManager::setConnectionCallback(MQTTConnectionCallback callback) {
  this->connectionCallback = callback;
  Log.notice("[mqtt] MQTT连接状态回调函数已设置\n");
}

void MQTTManager::loop() {
  if (client) {
    if (client->connected()) {
      client->loop();
    } else {
      handleReconnect();
    }
  }
}

void MQTTManager::setReconnectInterval(unsigned long interval) {
  this->reconnectInterval = interval;
  Log.notice("[mqtt] MQTT重连间隔设置为: %lu ms\n", interval);
}

void MQTTManager::setExponentialBackoff(bool enable) {
  this->useExponentialBackoff = enable;
  if (enable) {
    currentBackoffInterval = MIN_BACKOFF_INTERVAL;
    Log.notice("[mqtt] MQTT指数退避重连已启用\n");
  } else {
    Log.notice("[mqtt] MQTT指数退避重连已禁用\n");
  }
}

void MQTTManager::handleReconnect() {
  if (!client || !wifiClient || !reconnectEnabled) {
    return;
  }
  
  unsigned long now = millis();
  unsigned long waitInterval = useExponentialBackoff ? currentBackoffInterval : reconnectInterval;
  
  if (now - lastReconnectAttempt > waitInterval) {
    lastReconnectAttempt = now;
    
    Log.notice("[mqtt] 尝试重新连接到MQTT服务器 (间隔: %lu ms)...\n", waitInterval);
    
    // 确保clientId不为空
    if (strlen(clientId) == 0) {
      Log.error("[mqtt] MQTT客户端ID为空，无法连接\n");
      return;
    }
    
    // 通过统一入口重连（携带遗嘱消息）
    bool result = doConnect();
    
    if (result) {
      Log.notice("[mqtt] MQTT重连成功！\n");

      connected = true;
      currentBackoffInterval = MIN_BACKOFF_INTERVAL; // 重置退避间隔
      onConnectionStatusChanged(true, "重连成功");
      resubscribeTopics(); // 重新订阅所有主题
    } else {
      Log.error("[mqtt] MQTT重连失败，错误代码: %d\n", client->state());
      connected = false;
      
      // 指数退避
      if (useExponentialBackoff) {
        currentBackoffInterval *= 2;
        if (currentBackoffInterval > MAX_BACKOFF_INTERVAL) {
          currentBackoffInterval = MAX_BACKOFF_INTERVAL;
        }
        Log.notice("[mqtt] 下次重连间隔将增加到: %lu ms\n", currentBackoffInterval);
      }
      
      char reason[64];
      sprintf(reason, "重连失败，错误代码: %d", client->state());
      onConnectionStatusChanged(false, reason);
    }
  }
}

const char* MQTTManager::getServer() {
  return server;
}

uint16_t MQTTManager::getPort() {
  return port;
}

const char* MQTTManager::getClientId() {
  return clientId;
}

bool MQTTManager::doConnect() {
  // 遗嘱消息：设备异常断开时由 Broker 自动发布到 MQTT_TOPIC_WILL
  static const char* willTopic = MQTT_TOPIC_WILL;
  static const char* willMessage = "{\"online\":false}";
  static const uint8_t willQos = MQTT_WILL_QOS;
  static const bool willRetained = MQTT_WILL_RETAINED;

  bool result;
  if (strlen(username) > 0 && strlen(password) > 0) {
    result = client->connect(clientId, username, password,
                             willTopic, willQos, willRetained, willMessage);
  } else {
    result = client->connect(clientId, NULL, NULL,
                             willTopic, willQos, willRetained, willMessage);
  }
  return result;
}

void MQTTManager::onMessageReceived(char* topic, byte* payload, unsigned int length) {
  Log.notice("[mqtt] 收到MQTT消息，主题: %s, 长度: %d\n", topic, length);
  
  if (messageCallback) {
    messageCallback(topic, payload, length);
  } else {
    Log.notice("[mqtt] 未设置消息回调函数，消息被忽略\n");
  }
}

void MQTTManager::onConnectionStatusChanged(bool connected, const char* reason) {
  if (connectionCallback) {
    connectionCallback(connected, reason);
  }
}

void MQTTManager::addSubscriptionTopic(const char* topic, uint8_t qos) {
  if (subscriptionTopicCount >= MAX_SUBSCRIPTION_TOPICS) {
    Log.error("[mqtt] 订阅主题数量已达到上限: %d\n", MAX_SUBSCRIPTION_TOPICS);
    return;
  }
  
  strncpy(subscriptionTopics[subscriptionTopicCount].topic, topic, sizeof(subscriptionTopics[subscriptionTopicCount].topic) - 1);
  subscriptionTopics[subscriptionTopicCount].qos = qos;
  subscriptionTopicCount++;
  
  Log.notice("[mqtt] 已添加订阅主题: %s (QoS: %d)\n", topic, qos);
}

void MQTTManager::clearSubscriptionTopics() {
  for (int i = 0; i < MAX_SUBSCRIPTION_TOPICS; i++) {
    subscriptionTopics[i].topic[0] = '\0';
    subscriptionTopics[i].qos = 0;
  }
  subscriptionTopicCount = 0;
  Log.notice("[mqtt] 已清空所有订阅主题\n");
}

void MQTTManager::resubscribeTopics() {
  if (!client || !client->connected()) {
    Log.error("[mqtt] MQTT未连接，无法重新订阅主题\n");
    return;
  }
  
  Log.notice("[mqtt] 开始重新订阅所有主题...\n");
  for (int i = 0; i < subscriptionTopicCount; i++) {
    if (strlen(subscriptionTopics[i].topic) > 0) {
      bool result = client->subscribe(subscriptionTopics[i].topic, subscriptionTopics[i].qos);
      if (result) {
        Log.notice("[mqtt] 成功订阅主题: %s (QoS: %d)\n", subscriptionTopics[i].topic, subscriptionTopics[i].qos);
      } else {
        Log.error("[mqtt] 订阅主题失败: %s\n", subscriptionTopics[i].topic);
      }
    }
  }
  Log.notice("[mqtt] 主题重新订阅完成\n");
}

void MQTTManager::staticMessageCallback(char* topic, byte* payload, unsigned int length) {
  if (globalMqttManager) {
    globalMqttManager->onMessageReceived(topic, payload, length);
  }
}
