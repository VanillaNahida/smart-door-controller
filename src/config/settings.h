#ifndef SETTINGS_H
#define SETTINGS_H

#include <Preferences.h>
#include "config/config.h"

// 设备配置项（持久化存储在NVS，可通过配网页面修改）
struct DeviceSettings {
  bool nightMuteEnabled;   // 是否启用夜间静音
  int nightMuteStartHour;  // 夜间静音开始小时
  int nightMuteStartMin;   // 夜间静音开始分钟
  int nightMuteEndHour;    // 夜间静音结束小时
  int nightMuteEndMin;     // 夜间静音结束分钟
  bool startupMute;        // 启动时静音（联网前禁止语音模块发声）
};

// 设备配置管理类（基于NVS持久化）
class SettingsManager {
public:
  // 获取单例实例
  static SettingsManager& getInstance();

  // 初始化：从NVS加载配置（需在首次使用配置前调用）
  void begin();

  // 获取当前配置
  const DeviceSettings& get() const;

  // 保存配置到NVS
  void set(const DeviceSettings& s);

private:
  SettingsManager() {}
  SettingsManager(const SettingsManager&) = delete;
  SettingsManager& operator=(const SettingsManager&) = delete;

  Preferences prefs;       // NVS存储对象
  DeviceSettings settings; // 当前配置

  // 从NVS加载配置到内存（默认值取config.h中的编译期宏）
  void load();
};

#endif // SETTINGS_H
