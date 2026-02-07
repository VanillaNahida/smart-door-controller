#ifndef GPIO_H
#define GPIO_H

#include <Arduino.h>
#include "uart_manager.h"
#include "config/config.h"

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