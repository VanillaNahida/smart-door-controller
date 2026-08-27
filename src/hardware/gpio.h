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
  
  // 控制指定GPIO引脚（非阻塞：设置电平后由loop()在时长结束后自动复位）
  void controlPin(uint8_t pin, bool state, unsigned long duration);
  
  // 周期调用，用于检测并完成引脚复位（需在主循环中调用）
  void loop();
  
private:
  UARTManager* uartManager; // UART管理器指针
  
  // 动作复位状态
  bool actionActive;          // 是否有待复位的动作
  uint8_t actionPin;          // 当前动作引脚
  bool actionRestoreState;    // 复位时的电平状态
  unsigned long actionEndTime; // 复位时刻
  
  // 内部方法
  void setupPin(uint8_t pin);
};

#endif // GPIO_H