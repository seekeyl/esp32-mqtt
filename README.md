# ESP32 MQTT 传感器

基于 ESP32 的多功能传感器节点，通过 MQTT 协议上报倾角、温度、光照数据，并支持 OpenClaw 控制。

## 功能特性

### 传感器
- **MPU-6050** - 倾角/加速度传感器
- **LM35** - 温度传感器
- **光敏电阻** - 光照传感器

### 通信
- **WiFi** - 连接到局域网
- **MQTT** - 上报传感器数据到 MQTT Broker
- **OpenClaw** - 集成 AI 控制和 WhatsApp 报警

### 显示
- **ST7735 屏幕** - 实时显示状态

## 硬件清单

| 模块 | 型号 | 数量 |
|------|------|------|
| 主控 | ESP32 Dev Board | 1 |
| 屏幕 | ST7735 1.8" | 1 |
| 倾角传感器 | MPU-6050 | 1 |
| 温度传感器 | LM35 | 1 |
| 光照传感器 | 光敏电阻 | 1 |

详细接线见 [WIRING.md](./WIRING.md)

## MQTT 主题

### 上报主题
```
home/sensors/data
```

**消息格式：**
```json
{
  "tilt_angle": 16.5,
  "temperature": 16.6,
  "light": 624,
  "timestamp": "10:44:32",
  "device": "esp32_mqtt",
  "alert": false
}
```

### 控制主题
```
home/esp32/control
```

**支持的命令：**
- `LED_ON` - 开灯
- `LED_OFF` - 关灯
- `STATUS` - 请求状态

## 报警机制

### 阈值
- 倾角 > 30° 触发报警
- 温度 > 35°C 触发报警

### 通知
- 实时检测传感器数据
- 通过 MQTT 触发 WhatsApp 通知

## 屏幕显示

```
行1: === ESP32 ===    (绿色)
行2: IP: xxx.xxx.xxx   (白色)
行3: MQTT: OK        (绿色)
行4: Time: 10:44:xx   (青色)
行5: [ALERT]          (红色，报警时)
行6: Temp: 16.6C      (橙色)
行7: Tilt: 16.5       (黄色)
行8: Light: 624        (白色)
```

## 快速开始

### 1. 硬件连接
按照 WIRING.md 连接各模块

### 2. 配置 WiFi
编辑 src/main.cpp：
```cpp
const char* ssid = "你的WiFi名称";
const char* password = "你的WiFi密码";
```

### 3. 配置 MQTT
```cpp
const char* mqtt_server = "192.168.50.150";
const int mqtt_port = 1883;
```

### 4. 上传代码
```bash
pio run -t upload
```

## 命令行工具

### 1. 监听 MQTT 数据
```bash
# 监听传感器数据
mosquitto_sub -h 192.168.50.150 -p 1883 -t "home/sensors/data" -v
```

### 2. 发送 MQTT 命令
```bash
# 开灯
mosquitto_pub -h 192.168.50.150 -p 1883 -t "home/esp32/control" -m "LED_ON"

# 关灯
mosquitto_pub -h 192.168.50.150 -p 1883 -t "home/esp32/control" -m "LED_OFF"
```

### 3. 启动 Python 监控脚本
```bash
# 启动实时监控
python3 /home/seekey/dev/workspace/openclaw/esp32_mqtt/scripts/mqtt-monitor.py

# 后台运行
nohup python3 /home/seekey/dev/workspace/openclaw/esp32_mqtt/scripts/mqtt-monitor.py &

# 查看日志
tail -f /tmp/mqtt-monitor.log
```

## 文件结构

```
esp32_mqtt/
├── README.md              # 项目说明
├── WIRING.md             # 接线清单
├── platformio.ini         # PlatformIO 配置
├── src/
│   └── main.cpp          # 主程序
└── scripts/
    └── mqtt-monitor.py   # MQTT 监控脚本
```

## 相关项目

- [OpenClaw](https://github.com/openclaw/openclaw) - AI Gateway
- [MQTT Broker](../mqtt/) - Eclipse Mosquitto
