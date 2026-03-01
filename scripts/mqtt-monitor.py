#!/usr/bin/env python3
import paho.mqtt.client as mqtt
import json
import time
import subprocess
import sys

MQTT_HOST = "192.168.50.150"
MQTT_PORT = 1883
TOPIC = "home/sensors/data"
THRESHOLD = 30.0
TARGET = "+14843124960"
LAST_FILE = "/tmp/mqtt_last_alert.txt"
COOLDOWN = 60

print(f"Starting MQTT monitor: {MQTT_HOST}:{MQTT_PORT}", flush=True)
sys.stdout.flush()

def send_msg(msg):
    print(f"Sending WhatsApp: {msg[:30]}...", flush=True)
    subprocess.run(["openclaw", "message", "send", "--channel", "whatsapp", "--target", TARGET, "--message", msg])
    with open(LAST_FILE, 'w') as f:
        f.write(str(int(time.time())))

def on_connect(client, userdata, flags, rc, properties=None):
    print(f"Connected! rc={rc}", flush=True)
    client.subscribe(TOPIC)

def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload.decode())
        tilt = data.get('tilt_angle', 0)
        ts = data.get('timestamp', '')
        
        print(f"Received: tilt={tilt}°", flush=True)
        
        if tilt > THRESHOLD:
            try:
                last = int(open(LAST_FILE).read()) if open(LAST_FILE).read() else 0
            except:
                last = 0
            
            if time.time() - last > COOLDOWN:
                print(f"ALERT! Sending WhatsApp...", flush=True)
                send_msg(f"⚠️ 倾角报警！当前: {tilt}° 时间: {ts}")
            else:
                print(f"Cooldown, skip", flush=True)
        
        # 保存到文件
        with open('/tmp/esp32_tilt.json', 'w') as f:
            json.dump(data, f)
    except Exception as e:
        print(f"Error: {e}", flush=True)

client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
client.on_connect = on_connect
client.on_message = on_message

try:
    client.connect(MQTT_HOST, MQTT_PORT, 60)
    client.loop_forever()
except KeyboardInterrupt:
    print("Stopped")
