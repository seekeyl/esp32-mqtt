#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <NTPClient.h>
#include <WiFiUdp.h>

const char* ssid = "SSHome";
const char* password = "SeekeySherryHome";

const char* mqtt_server = "192.168.50.150";
const int mqtt_port = 1883;
const char* mqtt_client_id = "ESP32_MQTT";
const char* mqtt_topic_sensors = "home/sensors/data";
const char* mqtt_topic_control = "home/esp32/control";

#define LED_BUILTIN 2
#define MPU_ADDR 0x68
#define LM35_PIN 34
#define LIGHT_SENSOR_PIN 35
#define TILT_THRESHOLD 30.0
#define TEMP_THRESHOLD 35.0

#define TFT_CS 17
#define TFT_RST 4
#define TFT_DC 16
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 8*3600, 60000);

String ipAddress = "";
float displayAngle = -1;
float displayTemp = -1;
float displayLight = -1;
String mqttStatus = "Disconnected";
bool wasAlert = false;
String lastTime = "";

void callback(char* topic, byte* payload, unsigned int length);
WiFiClient wifiClient;
PubSubClient mqttClient(mqtt_server, mqtt_port, callback, wifiClient);
unsigned long lastMsgTime = 0;
const unsigned long MQTT_INTERVAL = 5000;

float readTiltAngle() {
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x3B);
  Wire.endTransmission(false);
  Wire.requestFrom(MPU_ADDR, 6);
  int16_t ax = Wire.read() << 8 | Wire.read();
  int16_t ay = Wire.read() << 8 | Wire.read();
  int16_t az = Wire.read() << 8 | Wire.read();
  float ax_g = ax / 16384.0;
  float ay_g = ay / 16384.0;
  float az_g = az / 16384.0;
  return atan2(sqrt(ax_g*ax_g + ay_g*ay_g), az_g) * 180 / PI;
}

float readTemperature() {
  int adc = analogRead(LM35_PIN);
  if (adc < 50) return 0.0;
  return adc * 0.08;
}

void drawUI() {
  tft.fillScreen(ST77XX_BLACK);
  tft.setTextSize(1);  
  tft.setTextColor(ST77XX_GREEN);
  tft.setCursor(0, 0);
  tft.println("=== ESP32 ===");  
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(0, 16);
  tft.print("IP: ");
  tft.println(ipAddress);
  tft.setTextColor(ST77XX_GREEN);
  tft.setCursor(0, 32);
  tft.print("MQTT: ");
  tft.println(mqttStatus);
  tft.setTextColor(ST77XX_CYAN);
  tft.setCursor(0, 48);
  tft.print("Time: ");
  tft.println(lastTime);
  tft.setTextColor(ST77XX_ORANGE);
  tft.setCursor(0, 64);
  tft.print("Temp: ");
  tft.setTextColor(ST77XX_YELLOW);
  tft.setCursor(0, 80);
  tft.print("Tilt: ");
  tft.setTextColor(ST77XX_WHITE);
  tft.setCursor(0, 96);
  tft.print("Light: ");
  tft.setTextColor(ST77XX_RED);
  tft.setCursor(0, 112);
  tft.print("        ");
}

void updateTime() {
  timeClient.update();
  String t = timeClient.getFormattedTime();
  if (t != lastTime) {
    tft.fillRect(36, 48, 60, 8, ST77XX_BLACK);
    tft.setCursor(36, 48);
    tft.setTextColor(ST77XX_CYAN);
    tft.println(t);
    lastTime = t;
  }
}

void updateTemp(float temp) {
  if (abs(temp - displayTemp) > 0.5) {
    tft.fillRect(36, 64, 60, 8, ST77XX_BLACK);
    tft.setCursor(36, 64);
    tft.setTextColor(ST77XX_ORANGE);
    tft.print(temp, 1);
    tft.print("C");
    displayTemp = temp;
  }
}

void updateAngle(float angle) {
  if (abs(angle - displayAngle) > 0.5) {
    tft.fillRect(36, 80, 60, 8, ST77XX_BLACK);
    tft.setCursor(36, 80);
    tft.setTextColor(ST77XX_YELLOW);
    tft.print(angle, 1);
    displayAngle = angle;
  }
}

void updateAlert(float tilt, float temp) {
  if (tilt > TILT_THRESHOLD || temp > TEMP_THRESHOLD) {
    tft.fillRect(0, 112, 128, 8, ST77XX_BLACK);
    tft.setCursor(0, 112);
    tft.setTextColor(ST77XX_RED);
    if (tilt > TILT_THRESHOLD && temp > TEMP_THRESHOLD) tft.print("ALERT T+P");
    else if (tilt > TILT_THRESHOLD) tft.print("ALERT Tilt");
    else tft.print("ALERT Temp");
  } else {
    tft.fillRect(0, 112, 128, 8, ST77XX_BLACK);
  }
}

void updateLight(int light) {
  if (abs(light - displayLight) > 10) {
    tft.fillRect(36, 96, 60, 8, ST77XX_BLACK);
    tft.setCursor(36, 96);
    tft.setTextColor(ST77XX_WHITE);
    tft.print(light);
    displayLight = light;
  }
}

void updateMQTTStatus(bool connected) {
  mqttStatus = connected ? "OK" : "X";
  tft.fillRect(36, 32, 80, 8, ST77XX_BLACK);
  tft.setCursor(36, 32);
  tft.setTextColor(connected ? ST77XX_GREEN : ST77XX_RED);
  tft.println(mqttStatus);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (int i = 0; i < length; i++) message += (char)payload[i];
  if (message == "LED_ON") digitalWrite(LED_BUILTIN, HIGH);
  else if (message == "LED_OFF") digitalWrite(LED_BUILTIN, LOW);
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    if (mqttClient.connect(mqtt_client_id)) {
      mqttClient.subscribe(mqtt_topic_control);
      updateMQTTStatus(true);
    } else {
      updateMQTTStatus(false);
      delay(5000);
    }
  }
}

void publishData(float tiltAngle, float temp, int lightValue) {
  timeClient.update();
  String ts = timeClient.getFormattedTime();
  
  String payload = "{";
  payload += "\"tilt_angle\":" + String(tiltAngle, 1);
  payload += ",\"temperature\":" + String(temp, 1);
  payload += ",\"light\":" + String(lightValue);
  payload += ",\"timestamp\":\"" + ts + "\"";
  payload += ",\"device\":\"esp32_mqtt\"";
  if (tiltAngle > TILT_THRESHOLD || temp > TEMP_THRESHOLD) {
    payload += ",\"alert\":true";
  }
  payload += "}";
  
  mqttClient.publish(mqtt_topic_sensors, payload.c_str());
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(LM35_PIN, INPUT);
  digitalWrite(LED_BUILTIN, LOW);
  Wire.begin();
  
  SPI.setFrequency(1000000);
  tft.initR(INITR_BLACKTAB);
  tft.fillScreen(ST77XX_BLACK);
  
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission();
  
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  ipAddress = WiFi.localIP().toString();
  
  timeClient.begin();
  reconnectMQTT();
  drawUI();
}

void loop() {
  if (!mqttClient.connected()) {
    reconnectMQTT();
  }
  mqttClient.loop();

  updateTime();

  float tiltAngle = readTiltAngle();
  float temperature = readTemperature();
  int lightValue = analogRead(LIGHT_SENSOR_PIN);
  if (lightValue < 10) lightValue = 0;
  
  updateTemp(temperature);
  updateAngle(tiltAngle);
  updateAlert(tiltAngle, temperature);
  updateLight(lightValue);

  unsigned long now = millis();
  if (tiltAngle > TILT_THRESHOLD || temperature > TEMP_THRESHOLD) {
    if (!wasAlert || (now - lastMsgTime > 1000)) {
      publishData(tiltAngle, temperature, lightValue);
      lastMsgTime = now;
      wasAlert = true;
    }
  } else {
    if (now - lastMsgTime > MQTT_INTERVAL) {
      publishData(tiltAngle, temperature, lightValue);
      lastMsgTime = now;
      wasAlert = false;
    }
  }
  delay(50);
}
