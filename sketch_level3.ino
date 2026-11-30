// ============================================================
// CHALLENGE LEVEL 3 - Node-RED + EMQX + Wokwi
// NIM : 2410020106
// Level 2 + buzzer (GPIO 4) + servo (GPIO 13) + mode AUTO/MANUAL
// Library: PubSubClient, DHT sensor library, ESP32Servo
// ============================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include <ESP32Servo.h>
#include "DHT.h"

#define DHTPIN      15
#define DHTTYPE     DHT22
#define LED_PIN     2
#define BUZZER_PIN  4
#define SERVO_PIN   13
#define BATAS_SUHU  35.0
#define PWM_FREQ    5000
#define PWM_RES     8

const char* ssid        = "Wokwi-GUEST";
const char* password    = "";
const char* mqtt_server = "broker.emqx.io";
const int   mqtt_port   = 1883;

#define TOPIC_SUHU          "iot/2410020106/sensor/suhu"
#define TOPIC_LED_CMD       "iot/2410020106/aktuator/led"
#define TOPIC_LED_STATUS    "iot/2410020106/status/led"
#define TOPIC_PWM_CMD       "iot/2410020106/aktuator/pwm"
#define TOPIC_PWM_STATUS    "iot/2410020106/status/pwm"
#define TOPIC_ALARM         "iot/2410020106/alarm/suhu"
#define TOPIC_MODE_CMD      "iot/2410020106/mode"
#define TOPIC_MODE_STATUS   "iot/2410020106/status/mode"
#define TOPIC_BUZZER_CMD    "iot/2410020106/aktuator/buzzer"
#define TOPIC_BUZZER_STATUS "iot/2410020106/status/buzzer"
#define TOPIC_SERVO_CMD     "iot/2410020106/aktuator/servo"
#define TOPIC_SERVO_STATUS  "iot/2410020106/status/servo"

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  #define PWM_ATTACH(pin)        ledcAttach(pin, PWM_FREQ, PWM_RES)
  #define PWM_WRITE(pin, duty)   ledcWrite(pin, duty)
#else
  #define PWM_CH 8
  #define PWM_ATTACH(pin)        do { ledcSetup(PWM_CH, PWM_FREQ, PWM_RES); ledcAttachPin(pin, PWM_CH); } while (0)
  #define PWM_WRITE(pin, duty)   ledcWrite(PWM_CH, duty)
#endif

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);
Servo servo;

unsigned long lastSend = 0;
bool  ledOn      = false;
int   pwmValue   = 255;
bool  autoMode   = false;   // default MANUAL
bool  buzzerOn   = false;
int   servoAngle = 0;
float lastTemp   = NAN;

// ---------- Publish status ----------
void publishLedStatus() {
  client.publish(TOPIC_LED_STATUS, ledOn ? "ON" : "OFF", true);
  char buf[8];
  itoa(pwmValue, buf, 10);
  client.publish(TOPIC_PWM_STATUS, buf, true);
}
void publishModeStatus() {
  client.publish(TOPIC_MODE_STATUS, autoMode ? "AUTO" : "MANUAL", true);
}
void publishBuzzerStatus() {
  client.publish(TOPIC_BUZZER_STATUS, buzzerOn ? "ON" : "OFF", true);
}
void publishServoStatus() {
  char buf[8];
  itoa(servoAngle, buf, 10);
  client.publish(TOPIC_SERVO_STATUS, buf, true);
}

// ---------- Aktuator ----------
void applyLed() {
  int duty = ledOn ? pwmValue : 0;
  PWM_WRITE(LED_PIN, duty);
  Serial.print("[GPIO 2] LED ");
  Serial.print(ledOn ? "ON" : "OFF");
  Serial.print(" | PWM = ");
  Serial.print(duty);
  Serial.println("/255");
}

void setBuzzer(bool on) {
  buzzerOn = on;
  if (on) tone(BUZZER_PIN, 2000);
  else    noTone(BUZZER_PIN);
  Serial.print("[GPIO 4] Buzzer ");
  Serial.println(on ? "ON" : "OFF");
  publishBuzzerStatus();
}

void setServo(int angle) {
  servoAngle = constrain(angle, 0, 180);
  servo.write(servoAngle);
  Serial.print("[GPIO 13] Servo = ");
  Serial.print(servoAngle);
  Serial.println(" derajat");
  publishServoStatus();
}

// Mode AUTO: suhu > 35 -> buzzer ON + servo 90, selain itu buzzer OFF + servo 0
void applyAuto(float t) {
  if (isnan(t)) return;
  if (t > BATAS_SUHU) {
    if (!buzzerOn)        setBuzzer(true);
    if (servoAngle != 90) setServo(90);
  } else {
    if (buzzerOn)         setBuzzer(false);
    if (servoAngle != 0)  setServo(0);
  }
}

// ---------- Callback MQTT ----------
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  String up = msg;
  up.toUpperCase();

  Serial.print("Terima [");
  Serial.print(topic);
  Serial.print("] = ");
  Serial.println(msg);

  if (strcmp(topic, TOPIC_LED_CMD) == 0) {
    if (up == "ON") {
      ledOn = true;
      if (pwmValue == 0) pwmValue = 255;
    } else if (up == "OFF") {
      ledOn = false;
    } else return;
    applyLed();
    publishLedStatus();
  }
  else if (strcmp(topic, TOPIC_PWM_CMD) == 0) {
    pwmValue = constrain(msg.toInt(), 0, 255);
    ledOn = (pwmValue > 0);
    applyLed();
    publishLedStatus();
  }
  else if (strcmp(topic, TOPIC_MODE_CMD) == 0) {
    if (up == "AUTO")        autoMode = true;
    else if (up == "MANUAL") autoMode = false;
    else return;
    Serial.print("Mode = ");
    Serial.println(autoMode ? "AUTO" : "MANUAL");
    publishModeStatus();
    if (autoMode) applyAuto(lastTemp);
  }
  else if (strcmp(topic, TOPIC_BUZZER_CMD) == 0) {
    if (autoMode) {
      Serial.println("Mode AUTO aktif -> perintah buzzer diabaikan");
      publishBuzzerStatus();
      return;
    }
    if (up == "ON")       setBuzzer(true);
    else if (up == "OFF") setBuzzer(false);
  }
  else if (strcmp(topic, TOPIC_SERVO_CMD) == 0) {
    if (autoMode) {
      Serial.println("Mode AUTO aktif -> perintah servo diabaikan");
      publishServoStatus();
      return;
    }
    setServo(msg.toInt());
  }
}

// ---------- WiFi & MQTT ----------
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
      client.subscribe(TOPIC_PWM_CMD);
      client.subscribe(TOPIC_MODE_CMD);
      client.subscribe(TOPIC_BUZZER_CMD);
      client.subscribe(TOPIC_SERVO_CMD);
      Serial.println("Subscribe: led, pwm, mode, buzzer, servo");
      publishLedStatus();
      publishModeStatus();
      publishBuzzerStatus();
      publishServoStatus();
    } else {
      Serial.print("gagal, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Servo dipasang lebih dulu agar timer PWM tidak bentrok dengan LED
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(0);

  PWM_ATTACH(LED_PIN);
  PWM_WRITE(LED_PIN, 0);

  pinMode(BUZZER_PIN, OUTPUT);
  noTone(BUZZER_PIN);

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
    lastTemp = t;

    char buf[10];
    dtostrf(t, 1, 1, buf);
    client.publish(TOPIC_SUHU, buf);
    Serial.print("Publish suhu -> ");
    Serial.println(buf);

    if (t > BATAS_SUHU) {
      client.publish(TOPIC_ALARM, "ALARM");
      Serial.println("!!! ALARM: suhu > 35 C -> publish ALARM");
    } else {
      client.publish(TOPIC_ALARM, "NORMAL");
    }

    if (autoMode) applyAuto(t);
  }
}
