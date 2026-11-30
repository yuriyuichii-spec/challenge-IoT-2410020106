// ============================================================
// CHALLENGE LEVEL 1 - Node-RED + EMQX + Wokwi
// NIM : 2410020106
// DHT22 (GPIO 15) -> suhu tiap 5 detik
// LED   (GPIO 2)  -> dikontrol "ON"/"OFF" dari dashboard
// ============================================================
#include <WiFi.h>
#include <PubSubClient.h>
#include "DHT.h"

#define DHTPIN   15
#define DHTTYPE  DHT22
#define LED_PIN  2

const char* ssid        = "Wokwi-GUEST";
const char* password    = "";
const char* mqtt_server = "broker.emqx.io";
const int   mqtt_port   = 1883;

#define TOPIC_SUHU       "iot/2410020106/sensor/suhu"
#define TOPIC_LED_CMD    "iot/2410020106/aktuator/led"
#define TOPIC_LED_STATUS "iot/2410020106/status/led"

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSend = 0;

void publishStatusLed(const char* s) {
  client.publish(TOPIC_LED_STATUS, s, true);
  Serial.print("Publish status LED -> ");
  Serial.println(s);
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();

  Serial.print("Terima [");
  Serial.print(topic);
  Serial.print("] = ");
  Serial.println(msg);

  if (strcmp(topic, TOPIC_LED_CMD) == 0) {
    if (msg == "ON") {
      digitalWrite(LED_PIN, HIGH);
      publishStatusLed("ON");
    } else if (msg == "OFF") {
      digitalWrite(LED_PIN, LOW);
      publishStatusLed("OFF");
    }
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
      publishStatusLed(digitalRead(LED_PIN) ? "ON" : "OFF");
    } else {
      Serial.print("gagal, rc=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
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
  }
}
