#include "settings.h"
#include <ArduinoLog.h>
#include <cstdio>

// 格式化"开始~结束"时间段字符串（ArduinoLog不支持%02d等宽度格式符，先用snprintf拼好）
static void formatTimeRange(const DeviceSettings& s, char* buf, size_t len) {
  snprintf(buf, len, "%02d:%02d~%02d:%02d",
           s.nightMuteStartHour, s.nightMuteStartMin,
           s.nightMuteEndHour, s.nightMuteEndMin);
}

SettingsManager& SettingsManager::getInstance() {
  static SettingsManager instance;
  return instance;
}

void SettingsManager::begin() {
  // 打开NVS命名空间并加载配置
  prefs.begin("settings", false);
  load();
  prefs.end();

  char range[16];
  formatTimeRange(settings, range, sizeof(range));
  Log.notice("[settings] 设备配置已加载: 夜间静音=%s, 时间段%s, 启动静音=%s\n",
             settings.nightMuteEnabled ? "开" : "关",
             range,
             settings.startupMute ? "开" : "关");
}

// 从NVS加载配置，未配置过的项使用如下默认值（默认夜间静音开启 22:00~次日07:00）
void SettingsManager::load() {
  settings.nightMuteEnabled = prefs.getBool("nightMute", true);
  settings.nightMuteStartHour = prefs.getInt("nmStartH", 22);
  settings.nightMuteStartMin = prefs.getInt("nmStartM", 0);
  settings.nightMuteEndHour = prefs.getInt("nmEndH", 7);
  settings.nightMuteEndMin = prefs.getInt("nmEndM", 0);
  settings.startupMute = prefs.getBool("startupMute", false);
}

// 保存配置到NVS
void SettingsManager::set(const DeviceSettings& s) {
  settings = s;

  prefs.begin("settings", false);
  prefs.putBool("nightMute", s.nightMuteEnabled);
  prefs.putInt("nmStartH", s.nightMuteStartHour);
  prefs.putInt("nmStartM", s.nightMuteStartMin);
  prefs.putInt("nmEndH", s.nightMuteEndHour);
  prefs.putInt("nmEndM", s.nightMuteEndMin);
  prefs.putBool("startupMute", s.startupMute);
  prefs.end();

  char range[16];
  formatTimeRange(s, range, sizeof(range));
  Log.notice("[settings] 设备配置已保存: 夜间静音=%s, 时间段%s, 启动静音=%s\n",
             s.nightMuteEnabled ? "开" : "关",
             range,
             s.startupMute ? "开" : "关");
}

const DeviceSettings& SettingsManager::get() const {
  return settings;
}
