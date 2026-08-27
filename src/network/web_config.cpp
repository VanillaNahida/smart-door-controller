#include "web_config.h"
#include <WiFi.h>
#include <ArduinoLog.h>
#include "display/oled.h"
#include "config/settings.h"

WebConfig::WebConfig(WiFiManager& wifiManager, UARTManager& uartManager) 
  : wifiManager(wifiManager), uartManager(uartManager), server(80) {
  // 构造函数
}

WebConfig::~WebConfig() {
  // 析构函数，停止Web服务器
  server.stop();
}

void WebConfig::startConfigPortal() {
  // 设置WiFi模式为接入点
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID);
  
  // 启动DNS服务器：把所有域名请求都解析到AP的IP，
  // 这样手机连接热点后访问任意地址都会被引到配网页（强制门户）
  dnsServer.start(53, "*", WiFi.softAPIP());
  
  // 初始化路由
  initRoutes();

  // 未匹配的任何路径都重定向到配网页
  server.onNotFound([this]() { handleNotFound(); });
  
  // 开始Web服务器
  server.begin();
  
  // 记录配网模式启动时间
  portalStartTime = millis();
  
  // 扫描WiFi网络但不输出额外日志
  scanWiFiNetworks();
  
  IPAddress apIP = WiFi.softAPIP();
  Log.notice("[web_config] 配网模式已启动\n");
  // 播放已进入配网模式语音
  uartManager.playConfigModeEntered();
  Log.notice("[web_config] 接入点SSID: %s\n", AP_SSID);
  Log.notice("[web_config] 接入点IP: %s\n", apIP.toString().c_str());
  Log.notice("[web_config] 请连接此WiFi，在浏览器访问 192.168.4.1\n");
}

void WebConfig::handleClient() {
  // 处理DNS查询，将客户端的域名请求解析到配网门户
  dnsServer.processNextRequest();
  server.handleClient();
}

String WebConfig::scanWiFiNetworks() {
  wifiList = "";
  int n = WiFi.scanNetworks();
  
  if (n > 0) {
    for (int i = 0; i < n; ++i) {
      // 只添加有信号的WiFi网络
      if (WiFi.RSSI(i) > -100) {
        String ssid = WiFi.SSID(i);
        // 转义HTML特殊字符
        ssid.replace("<", "&lt;");
        ssid.replace(">", "&gt;");
        ssid.replace("&", "&amp;");
        ssid.replace("\"", "&quot;");
        
        int rssi = WiFi.RSSI(i);
        int quality = 2 * (rssi + 100);
        if (quality > 100) quality = 100;
        
        wifiList += "<option value=\"" + ssid + "\">" + ssid + " (信号强度: " + quality + "%)</option>\n";
      }
      delay(10);
    }
  }
  
  // 只输出扫描结果统计，不输出每个网络的详细信息
  Log.notice("[web_config] 发现 %d 个WiFi网络\n", n);
  
  return wifiList;
}

IPAddress WebConfig::getPortalIP() {
  return WiFi.softAPIP();
}

void WebConfig::initRoutes() {
  // 处理根路径请求
  server.on("/", HTTP_GET, [this]() { handleRoot(); });
  
  // 处理重新扫描WiFi请求
  server.on("/rescan", HTTP_GET, [this]() { handleRescan(); });
  
  // 处理WiFi连接请求
  server.on("/connect", HTTP_POST, [this]() { handleConnect(); });
  
  // 处理保存设备配置请求（仅保存设置，不连接WiFi）
  server.on("/save", HTTP_POST, [this]() { handleSaveConfig(); });
}

String WebConfig::getConfigPageHTML() {
  const char* configPageHTML = R"=====(<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>智能门锁控制器 - WiFi配网</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 500px;
            margin: 0 auto;
            padding: 20px;
            text-align: center;
            background-color: #f5f5f5;
        }
        h1 {
            color: #333;
        }
        .container {
            background-color: white;
            padding: 20px;
            border-radius: 8px;
            box-shadow: 0 0 10px rgba(0,0,0,0.1);
        }
        select, input, button {
            width: 100%;
            padding: 10px;
            margin: 10px 0;
            border: 1px solid #ddd;
            border-radius: 4px;
            box-sizing: border-box;
        }
        button {
            background-color: #4CAF50;
            color: white;
            border: none;
            cursor: pointer;
            font-size: 16px;
        }
        button:hover {
            background-color: #45a049;
        }
        .settings {
            text-align: left;
            margin-top: 15px;
            border-top: 1px solid #eee;
            padding-top: 15px;
        }
        .settings label {
            display: inline-block;
            margin: 6px 0;
            vertical-align: middle;
        }
        .settings input[type="checkbox"] {
            width: auto;
            margin: 0 8px 0 0;
            vertical-align: middle;
        }
        .time-group {
            display: none;
            margin: 10px 0 10px 10px;
        }
        .time-group.visible {
            display: block;
        }
        .time-group label {
            min-width: 90px;
        }
        .time-group input[type="time"] {
            width: auto;
            margin: 6px 8px 6px 0;
            padding: 6px;
        }
        .hint {
            font-size: 12px;
            color: #999;
            margin: 2px 0;
        }
        .status {
            margin-top: 20px;
            padding: 10px;
            border-radius: 4px;
            display: none;
        }
        .success {
            background-color: #dff0d8;
            color: #3c763d;
            display: block;
        }
        .error {
            background-color: #f2dede;
            color: #a94442;
            display: block;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>智能门锁控制器</h1>
        <h2>WiFi配网</h2>
        <form id="configForm" onsubmit="return submitForm();">
            <label for="ssid">选择WiFi网络:</label>
            <select id="ssid" name="ssid">{{WIFI_LIST}}</select>
            
            <label for="password">WiFi密码:</label>
            <input type="password" id="password" name="password" placeholder="请输入WiFi密码" value="" />
            
            <div class="settings">
                <label><input type="checkbox" id="nightMute" onchange="toggleTimeInputs()" {{NIGHT_MUTE_CHECKED}} /> 启用夜间静音</label>
                <div class="time-group{{TIME_GROUP_VISIBLE}}" id="timeGroup">
                    <div>
                        <label>开始时间:</label>
                        <input type="time" id="nmStart" value="{{NIGHT_MUTE_START}}" />
                    </div>
                    <div>
                        <label>结束时间:</label>
                        <input type="time" id="nmEnd" value="{{NIGHT_MUTE_END}}" />
                    </div>
                    <div class="hint">此时间段内语音模块不发声，支持跨天（如22:00~次日07:00）</div>
                </div>
                <label><input type="checkbox" id="startupMute" {{STARTUP_MUTE_CHECKED}} /> 启动时静音（联网前禁止语音发声）</label>
            </div>
            
            <button type="submit">连接</button>
            <button type="button" onclick="saveConfig()">保存配置</button>
        </form>
        
        <div id="status" class="status"></div>
        
        <p style="margin-top: 20px;">
            <button onclick="rescanWiFi()">重新扫描WiFi</button>
        </p>
    </div>
    
    <script>
        function toggleTimeInputs() {
            const show = document.getElementById('nightMute').checked;
            const group = document.getElementById('timeGroup');
            if (show) {
                group.classList.add('visible');
            } else {
                group.classList.remove('visible');
            }
        }

        function submitForm() {
            const ssid = document.getElementById('ssid').value;
            const password = document.getElementById('password').value;
            const statusDiv = document.getElementById('status');
            
            if (!ssid) {
                statusDiv.className = 'status error';
                statusDiv.textContent = '请选择WiFi网络';
                return false;
            }
            
            statusDiv.className = 'status';
            statusDiv.textContent = '正在连接WiFi，请稍候...';
            statusDiv.style.display = 'block';
            
            // 提交配网请求到服务器
            const xhr = new XMLHttpRequest();
            xhr.open('POST', '/connect');
            xhr.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');
            xhr.onload = function() {
                if (xhr.status === 200) {
                    const response = JSON.parse(xhr.responseText);
                    if (response.success) {
                        statusDiv.className = 'status success';
                        statusDiv.textContent = 'WiFi连接成功！设备即将重启...';
                        // 禁用表单，防止重复提交
                        document.getElementById('configForm').style.display = 'none';
                    } else {
                        statusDiv.className = 'status error';
                        statusDiv.textContent = 'WiFi连接失败：' + response.message;
                    }
                } else {
                    statusDiv.className = 'status error';
                    statusDiv.textContent = '请求失败，请重试';
                }
            };
            xhr.onerror = function() {
                statusDiv.className = 'status error';
                statusDiv.textContent = '网络错误，请重试';
            };
            
            // 拼接语音配置参数
            let body = 'ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password);
            body += '&nightMute=' + (document.getElementById('nightMute').checked ? '1' : '0');
            body += '&startupMute=' + (document.getElementById('startupMute').checked ? '1' : '0');
            body += '&nmStart=' + encodeURIComponent(document.getElementById('nmStart').value);
            body += '&nmEnd=' + encodeURIComponent(document.getElementById('nmEnd').value);
            xhr.send(body);
            
            return false;
        }
        
        function saveConfig() {
            const statusDiv = document.getElementById('status');
            statusDiv.className = 'status';
            statusDiv.textContent = '正在保存配置...';
            statusDiv.style.display = 'block';
            
            // 提交设备配置保存请求（不连接WiFi）
            const xhr = new XMLHttpRequest();
            xhr.open('POST', '/save');
            xhr.setRequestHeader('Content-Type', 'application/x-www-form-urlencoded');
            xhr.onload = function() {
                if (xhr.status === 200) {
                    const response = JSON.parse(xhr.responseText);
                    if (response.success) {
                        statusDiv.className = 'status success';
                        statusDiv.textContent = '配置已保存';
                    } else {
                        statusDiv.className = 'status error';
                        statusDiv.textContent = '保存失败：' + response.message;
                    }
                } else {
                    statusDiv.className = 'status error';
                    statusDiv.textContent = '请求失败，请重试';
                }
            };
            xhr.onerror = function() {
                statusDiv.className = 'status error';
                statusDiv.textContent = '网络错误，请重试';
            };
            
            // 拼接语音配置参数
            let body = 'nightMute=' + (document.getElementById('nightMute').checked ? '1' : '0');
            body += '&startupMute=' + (document.getElementById('startupMute').checked ? '1' : '0');
            body += '&nmStart=' + encodeURIComponent(document.getElementById('nmStart').value);
            body += '&nmEnd=' + encodeURIComponent(document.getElementById('nmEnd').value);
            xhr.send(body);
        }
        
        function rescanWiFi() {
            const statusDiv = document.getElementById('status');
            statusDiv.className = 'status';
            statusDiv.textContent = '正在重新扫描WiFi，请稍候...';
            statusDiv.style.display = 'block';
            
            const xhr = new XMLHttpRequest();
            xhr.open('GET', '/rescan');
            xhr.onload = function() {
                if (xhr.status === 200) {
                    const select = document.getElementById('ssid');
                    select.innerHTML = xhr.responseText;
                    statusDiv.style.display = 'none';
                } else {
                    statusDiv.className = 'status error';
                    statusDiv.textContent = '扫描失败，请重试';
                }
            };
            xhr.send();
        }
    </script>
</body>
</html>)=====";
  
  // 加载已保存的设备配置，用于预填表单
  DeviceSettings s = SettingsManager::getInstance().get();
  String nightMuteChecked = s.nightMuteEnabled ? "checked" : "";
  String timeGroupVisible = s.nightMuteEnabled ? " visible" : "";
  String startupMuteChecked = s.startupMute ? "checked" : "";
  char nmStart[6], nmEnd[6];
  snprintf(nmStart, sizeof(nmStart), "%02d:%02d", s.nightMuteStartHour, s.nightMuteStartMin);
  snprintf(nmEnd, sizeof(nmEnd), "%02d:%02d", s.nightMuteEndHour, s.nightMuteEndMin);
  
  // 加载已保存的WiFi凭证，用于预填SSID与密码
  String savedSSID, savedPassword;
  wifiManager.loadWiFiCredentials(savedSSID, savedPassword);
  
  // 在WiFi下拉列表中预选已保存的SSID
  if (!savedSSID.isEmpty()) {
    String escSSID = savedSSID;
    escSSID.replace("&", "&amp;");
    escSSID.replace("<", "&lt;");
    escSSID.replace(">", "&gt;");
    escSSID.replace("\"", "&quot;");
    String target = "<option value=\"" + escSSID + "\"";
    if (wifiList.indexOf(target) >= 0) {
      wifiList.replace(target, "<option value=\"" + escSSID + "\" selected");
    }
  }
  
  // 转义密码中的HTML特殊字符，保证value属性有效
  String escPassword = savedPassword;
  escPassword.replace("&", "&amp;");
  escPassword.replace("<", "&lt;");
  escPassword.replace(">", "&gt;");
  escPassword.replace("\"", "&quot;");
  
  String page = configPageHTML;
  page.replace("{{WIFI_LIST}}", wifiList);
  page.replace("{{NIGHT_MUTE_CHECKED}}", nightMuteChecked);
  page.replace("{{TIME_GROUP_VISIBLE}}", timeGroupVisible);
  page.replace("{{STARTUP_MUTE_CHECKED}}", startupMuteChecked);
  page.replace("{{NIGHT_MUTE_START}}", nmStart);
  page.replace("{{NIGHT_MUTE_END}}", nmEnd);
  return page;
}

void WebConfig::handleRoot() {
  server.send(200, "text/html", getConfigPageHTML());
}

void WebConfig::handleRescan() {
  server.send(200, "text/plain", scanWiFiNetworks());
}

void WebConfig::handleConnect() {
  if (server.hasArg("ssid") && server.hasArg("password")) {
    String ssid = server.arg("ssid");
    String password = server.arg("password");
    
    // 解析并保存语音静音相关配置（独立于WiFi连接结果）
    DeviceSettings s = parseSettingsFromRequest();
    SettingsManager::getInstance().set(s);

    Log.notice("[web_config] 收到配网请求\n");
    Log.notice("[web_config] SSID: %s\n", ssid.c_str());
    Log.notice("[web_config] 正在验证WiFi密码...\n");
    
    // 切换到AP+STA模式，同时保持配网热点和尝试连接目标WiFi
    WiFi.mode(WIFI_AP_STA);
    
    // 尝试连接到用户指定的WiFi网络
    WiFi.begin(ssid.c_str(), password.c_str());
    
    // 等待最多10秒尝试连接
    unsigned long startTime = millis();
    bool connected = false;
    while (millis() - startTime < 10000 && !connected) {
      if (WiFi.status() == WL_CONNECTED) {
        connected = true;
      }
      delay(500);
    }
    
    if (connected) {
      // 密码正确，WiFi连接成功
      Log.notice("[web_config] 密码验证成功！\n");
      // 播放连接成功，设备即将重启语音
      uartManager.playConnectedDeviceRestarting();
      
      // 保存WiFi信息
      wifiManager.saveWiFiCredentials(ssid.c_str(), password.c_str());
      
      // OLED显示配网成功提示（连接成功，设备即将重启）
      OLEDManager::getInstance().notifyProvisionSuccess();
      
      // 发送成功响应给客户端
      server.send(200, "application/json", "{\"success\":true,\"message\":\"WiFi连接成功，设备即将重启...\"}");
      
      // 等待3秒让客户端收到响应
      delay(3000);
      
      Log.notice("[web_config] 配置完成，重启设备...\n");
      
      // 重启设备以应用新的WiFi设置
      ESP.restart();
    } else {
      // 密码错误，WiFi连接失败
      Log.notice("[web_config] 密码验证失败！\n");
      // 播放WiFi连接失败语音
      uartManager.playWiFiConnectFailed();
      
      // 保持AP模式，让用户可以重新输入
      WiFi.mode(WIFI_AP);
      
      // 发送失败响应给客户端
      server.send(200, "application/json", "{\"success\":false,\"message\":\"无法连接到WiFi，请检查密码是否正确\"}");
      
      Log.notice("[web_config] 请重新输入WiFi信息\n");
      
      // 重新扫描WiFi网络
      scanWiFiNetworks();
    }
  } else {
    server.send(400, "application/json", "{\"success\":false,\"message\":\"参数不完整\"}");
  }
}

void WebConfig::handleSaveConfig() {
  // 解析并保存设备配置（仅保存设置，不连接WiFi）
  DeviceSettings s = parseSettingsFromRequest();
  SettingsManager::getInstance().set(s);

  Log.notice("[web_config] 设备配置已保存（未连接WiFi）\n");
  server.send(200, "application/json", "{\"success\":true,\"message\":\"配置已保存\"}");
}

// 从HTTP请求中解析设备配置（缺失或非法参数时保留原值）
DeviceSettings WebConfig::parseSettingsFromRequest() {
  DeviceSettings s = SettingsManager::getInstance().get();
  s.nightMuteEnabled = server.arg("nightMute") == "1";
  s.startupMute = server.arg("startupMute") == "1";
  // 解析时间参数 "HH:MM"，缺失或非法时保留原值
  String nmStart = server.arg("nmStart");
  String nmEnd = server.arg("nmEnd");
  if (nmStart.length() == 5 && nmEnd.length() == 5) {
    s.nightMuteStartHour = nmStart.substring(0, 2).toInt();
    s.nightMuteStartMin = nmStart.substring(3, 5).toInt();
    s.nightMuteEndHour = nmEnd.substring(0, 2).toInt();
    s.nightMuteEndMin = nmEnd.substring(3, 5).toInt();
  }
  return s;
}

// 强制门户：任意未匹配的路径/域名都302重定向到配网页根路径
void WebConfig::handleNotFound() {
  server.sendHeader("Location", String("http://") + getPortalIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}