#ifndef GPIO_H
#define GPIO_H

#include <Arduino.h>
#include "uart_manager.h"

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
  
  // 设置UART管理器
  void setUARTManager(UARTManager* uartManager);
  
  // 执行动作控制
  void executeAction(const char* action);
  
  // 控制指定GPIO引脚
  void controlPin(uint8_t pin, bool state, unsigned long duration);
  
private:
  UARTManager* uartManager; // UART管理器指针
  
  // 内部方法
  void setupPin(uint8_t pin);
};

#endif // GPIO_H