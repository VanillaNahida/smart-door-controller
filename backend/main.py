import json
import logging
import paho.mqtt.client as mqtt
from flask import Flask, request, jsonify
from flask_cors import CORS
import time
import sys
import os
from functools import wraps

# 配置日志
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

# 从配置文件读取配置
def load_config():
    """从配置文件加载配置"""
    config_file = 'config.json'
    
    if not os.path.exists(config_file):
        logger.error(f"配置文件 {config_file} 不存在")
        sys.exit(1)
    
    try:
        with open(config_file, 'r', encoding='utf-8') as f:
            config = json.load(f)
        
        # 验证必要的配置项
        required_mqtt_keys = ['broker', 'port', 'control_topic', 'status_topic', 'will_topic', 'keepalive']
        required_api_keys = ['host', 'port', 'auth_token']
        
        if 'MQTT_CONFIG' not in config:
            logger.error("配置文件中缺少MQTT_CONFIG部分")
            sys.exit(1)
        
        if 'API_CONFIG' not in config:
            logger.error("配置文件中缺少API_CONFIG部分")
            sys.exit(1)
        
        for key in required_mqtt_keys:
            if key not in config['MQTT_CONFIG']:
                logger.error(f"MQTT_CONFIG中缺少必要的配置项: {key}")
                sys.exit(1)
        
        for key in required_api_keys:
            if key not in config['API_CONFIG']:
                logger.error(f"API_CONFIG中缺少必要的配置项: {key}")
                sys.exit(1)
        
        logger.info("配置文件加载成功")
        return config
        
    except json.JSONDecodeError as e:
        logger.error(f"配置文件格式错误: {e}")
        sys.exit(1)
    except Exception as e:
        logger.error(f"读取配置文件失败: {e}")
        sys.exit(1)

# 加载配置
config = load_config()
MQTT_CONFIG = config['MQTT_CONFIG']
API_CONFIG = config['API_CONFIG']

# 心跳超时阈值（秒）：超过此时间未收到心跳则判定设备离线
# 设备端心跳间隔为5秒，超时阈值需大于间隔并留余量，避免在线/离线状态抖动
HEARTBEAT_TIMEOUT = 15

# 设备运行状态
device_state = {
    'online': False,
    'last_heartbeat': None,     # 最后一次收到心跳的时间戳
    'online_since': None,       # 上线时间戳
    'offline_since': None,      # 掉线时间戳
    'firmware_version': None,
    'rssi': None,
    'ssid': None,
    'ip': None,
}

# 初始化Flask应用
app = Flask(__name__)
CORS(app)  # 新增：启用CORS

# MQTT客户端实例
mqtt_client = None
mqtt_connected = False

# 统一的RESTful响应格式
def api_response(data=None, message="ok", success=True, code=200, http_status=None):
    """生成统一格式的RESTful响应

    标准响应结构:
    {
        "success": true,      # 业务是否成功
        "code": 200,          # 业务/HTTP状态码
        "message": "ok",      # 可读信息
        "data": { ... }       # 业务数据
    }
    """
    if http_status is None:
        http_status = code
    return jsonify({
        "success": success,
        "code": code,
        "message": message,
        "data": data
    }), http_status

# 简单的认证装饰器
def token_required(f):
    @wraps(f)
    def decorated_function(*args, **kwargs):
        # 获取Authorization头
        auth_header = request.headers.get('Authorization')
        
        if not auth_header:
            return api_response(message="缺少认证令牌", success=False, code=401)
        
        # 检查Bearer令牌格式
        parts = auth_header.split()
        
        if len(parts) != 2 or parts[0].lower() != 'bearer':
            return api_response(message="认证头格式错误", success=False, code=401)
        
        token = parts[1]
        
        # 验证令牌
        if token != API_CONFIG['auth_token']:
            return api_response(message="无效的认证令牌", success=False, code=401)
        
        return f(*args, **kwargs)
    return decorated_function

# MQTT回调函数
def on_connect(client, userdata, flags, rc):
    global mqtt_connected
    if rc == 0:
        mqtt_connected = True
        logger.info(f"成功连接到MQTT服务器: {MQTT_CONFIG['broker']}:{MQTT_CONFIG['port']}")
        # 订阅设备心跳状态主题与遗嘱主题
        client.subscribe(MQTT_CONFIG['status_topic'], qos=0)
        client.subscribe(MQTT_CONFIG['will_topic'], qos=1)
        logger.info(f"已订阅状态主题: {MQTT_CONFIG['status_topic']}")
        logger.info(f"已订阅遗嘱主题: {MQTT_CONFIG['will_topic']}")
    else:
        mqtt_connected = False
        error_messages = {
            1: "协议版本错误",
            2: "客户端标识符无效",
            3: "服务器不可用",
            4: "用户名或密码错误",
            5: "未授权"
        }
        error_msg = error_messages.get(rc, f"未知错误代码: {rc}")
        logger.error(f"MQTT连接失败: {error_msg}")

def on_disconnect(client, userdata, rc):
    global mqtt_connected
    mqtt_connected = False
    if rc != 0:
        logger.warning(f"MQTT连接意外断开，代码: {rc}")
        # 尝试重连
        try_reconnect()
    else:
        logger.info("MQTT连接正常断开")

def on_message(client, userdata, msg):
    """处理收到的MQTT消息（心跳与遗嘱）"""
    topic = msg.topic
    try:
        payload = json.loads(msg.payload.decode('utf-8'))
    except (json.JSONDecodeError, UnicodeDecodeError) as e:
        logger.error(f"解析MQTT消息失败 topic={topic}: {e}")
        return

    now = time.time()

    if topic == MQTT_CONFIG['status_topic']:
        # 收到设备心跳，标记为在线
        was_online = device_state['online']
        device_state['online'] = True
        device_state['last_heartbeat'] = now
        # 由离线转为在线时，记录上线时间
        if not was_online or device_state['online_since'] is None:
            device_state['online_since'] = now
        device_state['offline_since'] = None
        # 更新网络信息
        device_state['firmware_version'] = payload.get('firmware_version')
        device_state['rssi'] = payload.get('rssi')
        device_state['ssid'] = payload.get('ssid')
        device_state['ip'] = payload.get('ip')
        logger.info(f"[心跳] 设备在线: SSID={device_state['ssid']}, RSSI={device_state['rssi']}, IP={device_state['ip']}")

    elif topic == MQTT_CONFIG['will_topic']:
        # 收到遗嘱消息：设备异常掉线
        device_state['online'] = False
        device_state['offline_since'] = now
        logger.warning(f"[遗嘱] 设备异常掉线: {payload}")

def try_reconnect():
    """尝试重新连接"""
    max_retries = 5
    for attempt in range(max_retries):
        try:
            logger.info(f"尝试重连 ({attempt + 1}/{max_retries})...")
            mqtt_client.reconnect()
            time.sleep(2)  # 等待连接建立
            
            if mqtt_connected:
                logger.info("重连成功")
                return True
        except Exception as e:
            logger.error(f"重连失败: {e}")
            time.sleep(2 * (attempt + 1))  # 指数退避
    
    logger.error("达到最大重连次数，连接失败")
    return False

def init_mqtt():
    """初始化MQTT客户端"""
    global mqtt_client, mqtt_connected
    
    try:
        # 创建MQTT客户端
        client_id = f"smart-door-api-{int(time.time())}"
        mqtt_client = mqtt.Client(client_id=client_id)
        
        # 设置回调函数
        mqtt_client.on_connect = on_connect
        mqtt_client.on_disconnect = on_disconnect
        mqtt_client.on_message = on_message
        
        # 设置认证（如果有）
        if MQTT_CONFIG['username'] and MQTT_CONFIG['password']:
            mqtt_client.username_pw_set(
                MQTT_CONFIG['username'], 
                MQTT_CONFIG['password']
            )
        
        # 连接到服务器
        mqtt_client.connect(
            MQTT_CONFIG['broker'],
            MQTT_CONFIG['port'],
            MQTT_CONFIG['keepalive']
        )
        
        # 启动MQTT循环
        mqtt_client.loop_start()
        
        # 等待连接建立
        logger.info("正在连接MQTT服务器...")
        for _ in range(10):  # 等待最多10秒
            if mqtt_connected:
                break
            time.sleep(1)
        
        if not mqtt_connected:
            logger.warning("MQTT连接可能失败，但API仍可运行")
        
        return True
        
    except Exception as e:
        logger.error(f"初始化MQTT客户端失败: {e}")
        return False

def publish_mqtt_message(action):
    """发布消息到MQTT"""
    global mqtt_client, mqtt_connected
    
    if not mqtt_connected or mqtt_client is None:
        logger.error("MQTT客户端未连接，无法发布消息")
        return False
    
    # 验证action
    valid_actions = ["on", "off", "stop", "lock"]
    if action not in valid_actions:
        logger.error(f"无效的action: {action}")
        return False
    
    # 构建消息
    message = json.dumps({"action": action})
    
    try:
        # 发布消息
        result = mqtt_client.publish(
            MQTT_CONFIG['control_topic'],
            message,
            qos=1
        )
        
        # 智能消息发布策略
        # 1. 首先尝试快速确认（2秒）
        if result.wait_for_publish(timeout=2):
            logger.info(f"成功发布消息: {message} 到主题: {MQTT_CONFIG['control_topic']}")
            return True
        
        # 2. 如果快速确认超时，检查消息状态
        if result.rc == 0:  # 0表示MQTT_ERR_SUCCESS，消息已进入发送队列
            # 对于QoS 1消息，即使确认超时，消息通常也会被broker接收
            logger.info(f"消息已发送到队列: {message} (确认响应延迟)")
            return True
        else:
            # 真正的发布失败
            logger.error(f"发布消息失败，错误码: {result.rc}, 消息: {message}")
            return False
            
    except Exception as e:
        logger.error(f"发布MQTT消息失败: {e}")
        return False

# Flask路由
@app.route('/')
def index():
    """主页"""
    return api_response(data={
        "service": "物联网智能门禁系统控制API",
        "version": "1.0.0",
        "mqtt_status": "connected" if mqtt_connected else "disconnected"
    })

@app.route('/health', methods=['GET'])
def health_check():
    """健康检查端点"""
    return api_response(data={
        "status": "healthy",
        "mqtt_connected": mqtt_connected,
        "service": "smart-door-controller"
    })

@app.route('/api/v1/command', methods=['POST'])
@token_required
def send_command():
    """发送命令到MQTT服务器
    
    请求示例:
    POST /api/v1/command
    Headers: 
        Authorization: Bearer your-secret-token-here
        Content-Type: application/json
    Body: {"action": "off"}
    """
    # 检查Content-Type
    if not request.is_json:
        return api_response(message="Content-Type必须是application/json", success=False, code=400)
    
    # 获取JSON数据
    data = request.get_json()
    
    if not data:
        return api_response(message="请求体为空或不是有效的JSON", success=False, code=400)
    
    # 检查action字段
    if 'action' not in data:
        return api_response(message="请求体必须包含action字段", success=False, code=400)
    
    action = data['action']
    
    # 验证action值
    valid_actions = ["on", "off", "stop", "lock"]
    if action not in valid_actions:
        return api_response(message=f"无效的action值。有效值: {', '.join(valid_actions)}", success=False, code=400)
    
    # 发布MQTT消息
    success = publish_mqtt_message(action)
    
    if success:
        return api_response(data={"action": action}, message=f"命令 '{action}' 已成功发送", code=200)
    else:
        return api_response(data={"action": action}, message=f"发送命令 '{action}' 失败", success=False, code=500)

@app.route('/api/v1/status', methods=['GET'])
@token_required
def get_status():
    """获取服务与门锁控制器状态

    返回字段说明:
    - mqtt_connected: 后端与Broker的连接状态
    - device.online: 门锁控制器是否在线（心跳正常）
    - device.firmware_version / rssi / ssid / ip: 最近一次心跳上报的网络信息
    - device.online_since / offline_since: 上/下线时间戳（Unix秒）
    - device.duration: 在线时长（秒）；在线=自上线起的时长，离线=冻结在掉线时刻的在线时长
    """
    now = time.time()

    # 动态判定在线状态：心跳超时则视为离线
    online = device_state['online']
    if online and device_state['last_heartbeat']:
        if now - device_state['last_heartbeat'] > HEARTBEAT_TIMEOUT:
            online = False
            if device_state['offline_since'] is None:
                device_state['offline_since'] = device_state['last_heartbeat'] + HEARTBEAT_TIMEOUT

    # 计算当前状态持续时长（在线时长，离线后冻结在掉线时刻）
    if online:
        duration = now - device_state['online_since'] if device_state['online_since'] else 0
    else:
        # 离线后显示最后一段在线时长，不再随当前时间走动
        if device_state['offline_since'] and device_state['online_since']:
            duration = device_state['offline_since'] - device_state['online_since']
        else:
            duration = 0

    return api_response(data={
        "mqtt_connected": mqtt_connected,
        "mqtt_broker": f"{MQTT_CONFIG['broker']}:{MQTT_CONFIG['port']}",
        "api_status": "running",
        "device": {
            "online": online,
            "firmware_version": device_state['firmware_version'],
            "rssi": device_state['rssi'],
            "ssid": device_state['ssid'],
            "ip": device_state['ip'],
            "last_heartbeat": device_state['last_heartbeat'],
            "online_since": device_state['online_since'],
            "offline_since": device_state['offline_since'],
            "duration": int(duration),
        }
    })

# 错误处理
@app.errorhandler(404)
def not_found(error):
    return api_response(message="请求的端点不存在", success=False, code=404)

@app.errorhandler(405)
def method_not_allowed(error):
    return api_response(message="不支持的HTTP方法", success=False, code=405)

@app.errorhandler(500)
def internal_error(error):
    logger.error(f"服务器内部错误: {error}")
    return api_response(message="服务器内部错误", success=False, code=500)

def cleanup():
    """清理资源"""
    global mqtt_client, mqtt_connected
    
    logger.info("正在关闭服务...")
    
    if mqtt_client:
        mqtt_client.loop_stop()
        mqtt_client.disconnect()
        mqtt_connected = False
        logger.info("MQTT连接已关闭")
    
    logger.info("服务已关闭")

def main():
    """主函数"""
    try:
        logger.info("=== 启动智能门控制API服务 ===")
        logger.info(f"MQTT服务器: {MQTT_CONFIG['broker']}:{MQTT_CONFIG['port']}")
        logger.info(f"API服务器: {API_CONFIG['host']}:{API_CONFIG['port']}")
        logger.info(f"API认证令牌: {API_CONFIG['auth_token']}")
        logger.info(f"控制主题: {MQTT_CONFIG['control_topic']}")
        logger.info(f"状态主题: {MQTT_CONFIG['status_topic']}")
        logger.info(f"遗嘱主题: {MQTT_CONFIG['will_topic']}")
        
        # 初始化MQTT
        mqtt_success = init_mqtt()
        
        if not mqtt_success:
            logger.warning("MQTT初始化失败，但API服务仍可启动")
        
        # 启动Flask应用
        logger.info(f"HTTP API服务启动在 http://{API_CONFIG['host']}:{API_CONFIG['port']}")
        app.run(
            host=API_CONFIG['host'],
            port=API_CONFIG['port'],
            debug=False,
            threaded=True
        )
        
    except KeyboardInterrupt:
        logger.info("收到中断信号")
    except Exception as e:
        logger.error(f"服务运行异常: {e}")
    finally:
        cleanup()

if __name__ == "__main__":
    main()
