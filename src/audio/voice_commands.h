#ifndef VOICE_COMMANDS_H
#define VOICE_COMMANDS_H
#include <stdint.h>
// 语音命令定义头文件
// 控制语音模块播放特定语音的十六进制命令

// 欢迎语
extern uint8_t welcome[];
// 连接成功
extern uint8_t connecting_sucessfully[];
// 联网中，请稍后
extern uint8_t connecting_network[];
// 网络连接失败
extern uint8_t connecting_network_failed[];
// 无法连接到服务器提示
extern uint8_t connecting_network_failed_prompt[];
// 无线网络连接成功
extern uint8_t wireless_network_connected[];
// 已连接到服务器
extern uint8_t connected_to_server[];
// 与服务器断开连接
extern uint8_t disconnected_from_server[];
// 正在连接无线网络
extern uint8_t connecting_wireless_network[];
// 正在连接无线网络2
extern uint8_t connecting_wireless_network_2[];
// 正在重连服务器
extern uint8_t reconnecting_to_server[];
// 正在进入配网模式
extern uint8_t entering_config_mode[];
// 已进入配网模式
extern uint8_t config_mode_entered[];
// 连接成功，设备即将重启
extern uint8_t connected_device_restarting[];
// 手动进入配网模式
extern uint8_t manual_config_mode[];
// 退出配网模式
extern uint8_t exit_config_mode[];
// 已发送开门指令
extern uint8_t door_open_command_sent[];
// 已发送关门指令
extern uint8_t door_close_command_sent[];
// 已发送停止指令
extern uint8_t door_stop_command_sent[];
// 已发送锁门指令
extern uint8_t door_lock_command_sent[];

#endif // VOICE_COMMANDS_H