#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <DHT.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>

// ─── Wi-Fi e MQTT ───────────────────────────────────────
const char* SSID        = "Wokwi-GUEST";
const char* PASSWORD    = "";

const char* BROKER_MQTT = "74.235.202.170";
const int   BROKER_PORT = 1883;

// ─── Device ─────────────────────────────────────────────
const char* DEVICE_ID = "lamp003";
const char* ID_MQTT   = "fiware_001";

// ─── Tópicos MQTT ───────────────────────────────────────
const char* TOPICO_SUBSCRIBE      = "/TEF/lamp003/cmd";
const char* TOPICO_PUBLISH_STATUS = "/TEF/lamp003/attrs";
const char* TOPICO_PUBLISH_BPM    = "/TEF/lamp003/attrs/bpm";
const char* TOPICO_PUBLISH_SPO2   = "/TEF/lamp003/attrs/spo2";
const char* TOPICO_PUBLISH_SENSOR = "/TEF/lamp003/attrs/sensor";

// ─── Pinos ──────────────────────────────────────────────
#define DHT_PIN   4
#define DHT_TYPE  DHT22
#define POT_PIN   34   // Simula MAX30102 (GPIO34 – somente leitura)
#define SDA_PIN   21
#define SCL_PIN   22

// ─── Display OLED ───────────────────────────────────────
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1

// ─── Objetos ────────────────────────────────────────────
DHT              dht(DHT_PIN, DHT_TYPE);
Adafruit_MPU6050 mpu;
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
WiFiClient       wifiClient;
PubSubClient     mqttClient(wifiClient);

// ─── Métricas ───────────────────────────────────────────
float temperature  = 0;
int   heartRate    = 0;
float spo2         = 0;
long  stepCount    = 0;
float lastAccelMag = 0;

// ─── Timers não-bloqueantes ─────────────────────────────
unsigned long lastPublish     = 0;
unsigned long lastMqttAttempt = 0;
unsigned long lastWifiCheck   = 0;

const unsigned long PUBLISH_INTERVAL   = 5000;
const unsigned long MQTT_RETRY_INTERVAL = 5000;
const unsigned long WIFI_RETRY_INTERVAL = 10000;

// ────────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  dht.begin();
  initMPU();
  initDisplay();
  connectWiFi();  // tenta por até 15s no boot

  mqttClient.setServer(BROKER_MQTT, BROKER_PORT);
  mqttClient.setCallback(mqttCallback);

  Serial.println("CareFit lamp003 iniciado!");
}

// ────────────────────────────────────────────────────────
void loop() {
  // ── Reconexão Wi-Fi não-bloqueante ──────────────────
  if (WiFi.status() != WL_CONNECTED) {
    if (millis() - lastWifiCheck >= WIFI_RETRY_INTERVAL) {
      lastWifiCheck = millis();
      Serial.println("Wi-Fi caiu. Reconectando...");
      WiFi.disconnect();
      WiFi.begin(SSID, PASSWORD);
    }
    updateDisplay();  // mostra estado mesmo sem rede
    return;
  }

  // ── Reconexão MQTT não-bloqueante ───────────────────
  if (!mqttClient.connected()) {
    if (millis() - lastMqttAttempt >= MQTT_RETRY_INTERVAL) {
      lastMqttAttempt = millis();
      Serial.print("Tentando MQTT... ");
      String clientId = String(ID_MQTT) + "-" + String(random(0xffff), HEX);
      if (mqttClient.connect(clientId.c_str())) {
        Serial.println("conectado!");
        mqttClient.subscribe(TOPICO_SUBSCRIBE);
        // publica status inicial
        mqttClient.publish(TOPICO_PUBLISH_STATUS, "s|on");
      } else {
        Serial.print("falhou, rc=");
        Serial.println(mqttClient.state());
      }
    }
    updateDisplay();  // sensores e display continuam funcionando
    return;
  }

  mqttClient.loop();

  // ── Leitura dos sensores ─────────────────────────────
  readDHT22();
  readPotenciometro();
  countSteps();

  // ── Publicação periódica ─────────────────────────────
  if (millis() - lastPublish >= PUBLISH_INTERVAL) {
    lastPublish = millis();
    publishMetrics();
    updateDisplay();
  }
}

// ─── Callback de comandos recebidos ─────────────────────
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.print("Comando recebido [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(msg);

  // Exemplo: lamp003@on|  ou  lamp003@off|
  if (msg.indexOf("@on") >= 0) {
    mqttClient.publish(TOPICO_PUBLISH_STATUS, "s|on");
  } else if (msg.indexOf("@off") >= 0) {
    mqttClient.publish(TOPICO_PUBLISH_STATUS, "s|off");
  }
}

// ─── Inicialização MPU6050 ───────────────────────────────
void initMPU() {
  if (!mpu.begin()) {
    Serial.println("MPU6050 nao encontrado!");
    return;
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.println("MPU6050 OK");
}

// ─── Inicialização Display OLED ──────────────────────────
void initDisplay() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED nao encontrado!");
    return;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(20, 28);
  display.println("CareFit lamp003");
  display.display();
  delay(1500);
}

// ─── Leitura DHT22 ───────────────────────────────────────
void readDHT22() {
  float t = dht.readTemperature();
  if (!isnan(t)) temperature = t;
}

// ─── Simulação MAX30102 via Potenciômetro ────────────────
//
//  ADC 12-bit (0–4095) mapeado para zonas fisiológicas:
//    < 50          → sem dedo  (HR=0, SpO2=0)
//    50  – 799     → repouso   (HR 50–65,  SpO2 95–96%)
//    800 – 2799    → normal    (HR 65–100, SpO2 96–99%)
//    2800 – 4095   → esforço   (HR 100–180, SpO2 92–96%)
//
void readPotenciometro() {
  int raw = analogRead(POT_PIN);

  if (raw < 50) {
    heartRate = 0;
    spo2      = 0.0;
  } else if (raw < 800) {
    heartRate = map(raw, 50, 799, 50, 65)   + random(-2, 3);
    spo2      = map(raw, 50, 799, 950, 960) / 10.0 + random(-2, 3) * 0.1;
  } else if (raw < 2800) {
    heartRate = map(raw, 800, 2799, 65, 100)  + random(-3, 4);
    spo2      = map(raw, 800, 2799, 960, 990) / 10.0 + random(-1, 2) * 0.1;
  } else {
    heartRate = map(raw, 2800, 4095, 100, 180) + random(-3, 4);
    spo2      = map(raw, 2800, 4095, 960, 920) / 10.0 + random(-2, 2) * 0.1;
  }

  heartRate = constrain(heartRate, 0, 200);
  spo2      = constrain(spo2, 0.0, 100.0);
}

// ─── Contagem de passos (MPU6050) ────────────────────────
void countSteps() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  float mag = sqrt(
    a.acceleration.x * a.acceleration.x +
    a.acceleration.y * a.acceleration.y +
    a.acceleration.z * a.acceleration.z
  );

  if (abs(mag - lastAccelMag) > 2.5) stepCount++;
  lastAccelMag = mag;
}

// ─── Publicação MQTT ─────────────────────────────────────
void publishMetrics() {
  // Status geral (JSON)
  StaticJsonDocument<256> doc;
  doc["device"]   = DEVICE_ID;
  doc["ts"]       = millis();
  doc["bpm"]      = heartRate;
  doc["spo2"]     = spo2;
  doc["steps"]    = stepCount;
  doc["temp"]     = temperature;

  char payload[256];
  serializeJson(doc, payload);
  mqttClient.publish(TOPICO_PUBLISH_STATUS, payload);

  // Tópicos individuais
  mqttClient.publish(TOPICO_PUBLISH_BPM,    String(heartRate).c_str());
  mqttClient.publish(TOPICO_PUBLISH_SPO2,   String(spo2, 1).c_str());
  mqttClient.publish(TOPICO_PUBLISH_SENSOR, String(temperature, 1).c_str());

  Serial.println("Publicado: " + String(payload));

  // Alertas
  if (heartRate > 100)
    mqttClient.publish("/TEF/lamp003/attrs/alert", "high_bpm");
  if (spo2 > 0 && spo2 < 94.0)
    mqttClient.publish("/TEF/lamp003/attrs/alert", "low_spo2");
  if (stepCount >= 5000)
    mqttClient.publish("/TEF/lamp003/attrs/achievement", "step_goal");
}

// ─── Display OLED ────────────────────────────────────────
void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.print("lamp003");

  // Status de rede
  display.setCursor(72, 0);
  if (WiFi.status() != WL_CONNECTED)       display.print("NoWiFi");
  else if (!mqttClient.connected())         display.print("NoMQTT");
  else                                      display.print("OK");

  display.setCursor(0, 14);
  display.print(heartRate == 0 ? "FC: -- bpm" : "FC: " + String(heartRate) + " bpm");

  display.setCursor(0, 26);
  display.print(spo2 == 0.0 ? "SpO2: --.-%"  : "SpO2: " + String(spo2, 1) + "%");

  display.setCursor(0, 38);
  display.print("Passos: " + String(stepCount));

  display.setCursor(0, 50);
  display.print("Temp: " + String(temperature, 1) + " C");

  display.display();
}

// ─── Wi-Fi (boot, com timeout) ───────────────────────────
void connectWiFi() {
  Serial.print("Conectando WiFi");
  WiFi.begin(SSID, PASSWORD);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED)
    Serial.println("\nWiFi: " + WiFi.localIP().toString());
  else
    Serial.println("\nSem WiFi no boot. Tentará no loop.");
}
