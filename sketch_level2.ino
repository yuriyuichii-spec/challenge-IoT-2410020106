// ============================================================
// CHALLENGE LEVEL 2 - Node-RED + EMQX + Wokwi
// NIM : 2410020106
// Level 1 + PWM kecerahan LED (0-255) + alarm suhu > 35 C
// ============================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

#define DHTPIN      15
#define DHTTYPE     DHT22
#define LED_PIN     2
#define BATAS_SUHU  35.0
#define PWM_FREQ    5000
#define PWM_RES     8      // 8 bit -> 0..255

const char* ssid        = "Wokwi-GUEST";
const char* password    = "";
const char* mqtt_server = "broker.emqx.io";
const int   mqtt_port   = 1883;

#define TOPIC_SUHU       "iot/2410020106/sensor/suhu"
#define TOPIC_LED_CMD    "iot/2410020106/aktuator/led"
#define TOPIC_LED_STATUS "iot/2410020106/status/led"
#define TOPIC_PWM_CMD    "iot/2410020106/aktuator/pwm"
#define TOPIC_PWM_STATUS "iot/2410020106/status/pwm"
#define TOPIC_ALARM      "iot/2410020106/alarm/suhu"

// --- Kompatibel ESP32 Arduino core 3.x dan 2.x ---
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define PWM_ATTACH(pin)        ledcAttach(pin, PWM_FREQ, PWM_RES)
  #define PWM_WRITE(pin, duty)   ledcWrite(pin, duty)
#else
  #define PWM_CH 0
  #define PWM_ATTACH(pin)        do { ledcSetup(PWM_CH, PWM_FREQ, PWM_RES); ledcAttachPin(pin, PWM_CH); } while (0)
  #define PWM_WRITE(pin, duty)   ledcWrite(PWM_CH, duty)
#endif

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSend = 0;
bool ledOn    = false;
int  pwmValue = 255;

void applyLed() {
  int duty = ledOn ? pwmValue : 0;
  PWM_WRITE(LED_PIN, duty);
  Serial.print("[GPIO 2] LED ");
  Serial.print(ledOn ? "ON" : "OFF");
  Serial.print(" | PWM = ");
  Serial.print(duty);
  Serial.print("/255 (kecerahan ");
  Serial.print(duty * 100 / 255);
  Serial.println("%)");
}

void publishStatus() {
  client.publish(TOPIC_LED_STATUS, ledOn ? "ON" : "OFF", true);
  char buf[8];
  itoa(pwmValue, buf, 10);
  client.publish(TOPIC_PWM_STATUS, buf, true);
  Serial.print("Publish status -> LED=");
  Serial.print(ledOn ? "ON" : "OFF");
  Serial.print(", PWM=");
  Serial.println(buf);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();

  Serial.print("Terima [");
  Serial.print(topic);
  Serial.print("] = ");
  Serial.println(msg);

  if (strcmp(topic, TOPIC_LED_CMD) == 0) {
    String m = msg;
    m.toUpperCase();
    if (m == "ON") {
      ledOn = true;
      if (pwmValue == 0) pwmValue = 255;
    } else if (m == "OFF") {
      ledOn = false;
    } else {
      return;
    }
    applyLed();
    publishStatus();
  }
  else if (strcmp(topic, TOPIC_PWM_CMD) == 0) {
    int v = constrain(msg.toInt(), 0, 255);
    pwmValue = v;
    ledOn = (v > 0);
    applyLed();
    publishStatus();
  }
}

void setup_wifi() {
  Serial.print("Menghubungkan WiFi");
  WiFi.begin(ssid, password, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  Serial.println("\nWiFi terhubung");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Menghubungkan MQTT...");
    String clientId = "esp32-2410020106-" + String(random(0xffff), HEX);
    if (client.connect(clientId.c_str())) {
      Serial.println("terhubung");
      client.subscribe(TOPIC_LED_CMD);
      Serial.println("Subscribe: " TOPIC_LED_CMD);
      client.subscribe(TOPIC_PWM_CMD);
      Serial.println("Subscribe: " TOPIC_PWM_CMD);
      publishStatus();
    } else {
      Serial.print("gagal, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  PWM_ATTACH(LED_PIN);
  PWM_WRITE(LED_PIN, 0);
  dht.begin();
  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  if (millis() - lastSend >= 5000) {
    lastSend = millis();
    float t = dht.readTemperature();
    if (isnan(t)) {
      Serial.println("Gagal baca DHT22");
      return;
    }
    char buf[10];
    dtostrf(t, 1, 1, buf);
    client.publish(TOPIC_SUHU, buf);
    Serial.print("Publish suhu -> ");
    Serial.println(buf);

    // Alarm suhu
    if (t > BATAS_SUHU) {
      client.publish(TOPIC_ALARM, "ALARM");
      Serial.println("!!! ALARM: suhu > 35 C -> publish ALARM");
    } else {
      client.publish(TOPIC_ALARM, "NORMAL");
    }
  }
}
