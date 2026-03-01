# MQTT 配置信息

## Broker 信息

| 配置项 | 值 |
|--------|-----|
| 地址 | 192.168.50.150 |
| 端口 | 1883 |
| 协议 | MQTT |
| WebSocket 端口 | 9001 |

## 主题

| 主题 | 方向 | 说明 |
|------|------|------|
| `home/sensors/data` | ESP32 → Broker | 传感器数据上报 |
| `home/esp32/control` | Broker → ESP32 | 控制命令下发 |

## ESP32 设备

| 设备 ID | 类型 |
|---------|------|
| ESP32_MQTT | MPU-6050 倾斜传感器 + ST7735 屏幕 |

## 硬件连接

| 模块 | 引脚 |
|------|------|
| MPU-6050 | SDA=21, SCL=22 |
| ST7735 屏幕 | CS=17, RST=4, DC=16 |
| LED | GPIO 2 (内置) |

## 测试命令

```bash
# 订阅所有传感器数据
docker exec mosquitto mosquitto_sub -t "home/sensors/#" -v

# 订阅控制命令
docker exec mosquitto mosquitto_sub -t "home/esp32/control" -v

# 发布控制命令（开灯）
docker exec mosquitto mosquitto_pub -t "home/esp32/control" -m "LED_ON"

# 发布控制命令（关灯）
docker exec mosquitto mosquitto_pub -t "home/esp32/control" -m "LED_OFF"
```

## 消息格式

### 传感器数据 (ESP32 → MQTT)

```json
{
  "tilt_angle": 25.5,
  "timestamp": "12:34:56",
  "device": "esp32_mqtt"
}
```

### 控制命令 (MQTT → ESP32)

支持的命令：
- `LED_ON` - 开灯
- `LED_OFF` - 关灯
- `STATUS` - 请求状态

## 屏幕显示

| 位置 | 内容 |
|------|------|
| 第1行 | === ESP32 MQTT === |
| 第3行 | IP: xxx.xxx.xxx.xxx |
| 第5行 | MQTT: Connected/Disconnected |
| 第9-10行 | 倾角: xx.x |

## 功能说明

- 每 **10 秒** 读取 MPU-6050 倾斜角度
- 通过 MQTT 上报到 `home/sensors/data` 主题
- 屏幕实时显示：IP、MQTT 状态、倾斜角度
- 串口同时输出倾斜角度
