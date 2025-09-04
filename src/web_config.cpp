#include "web_config.h"
#include <WiFi.h>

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
  
  // 初始化路由
  initRoutes();
  
  // 开始Web服务器
  server.begin();
  
  // 记录配网模式启动时间
  portalStartTime = millis();
  
  // 扫描WiFi网络但不输出额外日志
  scanWiFiNetworks();
  
  IPAddress apIP = WiFi.softAPIP();
  Serial.println();
  Serial.println("===================================");
  Serial.println("            配网模式已启动         ");
  Serial.println("===================================");
  // 播放已进入配网模式语音
  uartManager.playConfigModeEntered();
  Serial.print("[配网] 接入点SSID: ");
  Serial.println(AP_SSID);
  Serial.print("[配网] 接入点IP: ");
  Serial.println(apIP);
  Serial.println("[配网] 请连接此WiFi，在浏览器访问 192.168.4.1");
  Serial.println("===================================");
}

void WebConfig::handleClient() {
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
  Serial.print("[WiFi扫描] 发现 ");
  Serial.print(n);
  Serial.println(" 个WiFi网络");
  
  return wifiList;
}

bool WebConfig::isTimeout() {
  return millis() - portalStartTime >= CONFIG_TIMEOUT;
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
            <input type="password" id="password" name="password" placeholder="请输入WiFi密码" />
            
            <button type="submit">连接</button>
        </form>
        
        <div id="status" class="status"></div>
        
        <p style="margin-top: 20px;">
            <button onclick="rescanWiFi()">重新扫描WiFi</button>
        </p>
    </div>
    
    <script>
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
            xhr.send('ssid=' + encodeURIComponent(ssid) + '&password=' + encodeURIComponent(password));
            
            return false;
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
  
  String page = configPageHTML;
  page.replace("{{WIFI_LIST}}", wifiList);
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
    
    Serial.println();
    Serial.println("===================================");
    Serial.println("            收到配网请求          ");
    Serial.println("===================================");
    Serial.print("[配网] SSID: ");
    Serial.println(ssid);
    Serial.println("[配网] 正在验证WiFi密码...");
    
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
      Serial.println("[配网] 密码验证成功！");
      // 播放连接成功，设备即将重启语音
      uartManager.playConnectedDeviceRestarting();
      
      // 保存WiFi信息
      wifiManager.saveWiFiCredentials(ssid.c_str(), password.c_str());
      
      // 发送成功响应给客户端
      server.send(200, "application/json", "{\"success\":true,\"message\":\"WiFi连接成功，设备即将重启...\"}");
      
      // 等待3秒让客户端收到响应
      delay(3000);
      
      Serial.println("[配网] 配置完成，重启设备...");
      Serial.println("===================================");
      
      // 重启设备以应用新的WiFi设置
      ESP.restart();
    } else {
      // 密码错误，WiFi连接失败
      Serial.println("[配网] 密码验证失败！");
      // 播放WiFi连接失败语音
      uartManager.playWiFiConnectFailed();
      
      // 保持AP模式，让用户可以重新输入
      WiFi.mode(WIFI_AP);
      
      // 发送失败响应给客户端
      server.send(200, "application/json", "{\"success\":false,\"message\":\"无法连接到WiFi，请检查密码是否正确\"}");
      
      Serial.println("[配网] 请重新输入WiFi信息");
      Serial.println("===================================");
      
      // 重新扫描WiFi网络
      scanWiFiNetworks();
    }
  } else {
    server.send(400, "application/json", "{\"success\":false,\"message\":\"参数不完整\"}");
  }
}