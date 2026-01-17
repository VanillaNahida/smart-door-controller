#ifndef GPIO_H
#define GPIO_H

#include <Arduino.h>

// GPIO引脚定义
#define GPIO_ACTION_ON_PIN    13
#define GPIO_ACTION_OFF_PIN   12
#define GPIO_ACTION_STOP_PIN  14
#define GPIO_ACTION_LOCK_PIN  27

// 操作持续时间（毫秒）
#define GPIO_ACTION_DURATION  600

class GPIOManager {
public:
  GPIOManager();
  ~GPIOManager();
  
  // 初始化GPIO
  void initialize();
  
  // 执行动作控制
  void executeAction(const char* action);
  
  // 控制指定GPIO引脚
  void controlPin(uint8_t pin, bool state, unsigned long duration);
  
private:
  // 内部方法
  void setupPin(uint8_t pin);
};

#endif // GPIO_H