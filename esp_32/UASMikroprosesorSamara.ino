#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <Preferences.h>

/* ================= WIFI & MQTT ================= */
const char* ssid = "Samara";
const char* password = "00198200";

const char* mqtt_server = "1d7f2551ddd141aa90ce7cdb20a06a25.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;
const char* mqtt_topic = "iot/esp32/status";
const char* mqtt_control_topic = "iot/esp32/control";
const char* mqtt_user = "hivemq.webclient.1770299303497";
const char* mqtt_pass = "VF6>8Df%1E;gGpu:Rmj2";

/* ================= PIN ================= */
#define LED1_PIN 25
#define LED2_PIN 26
#define LED3_PIN 14

#define BUTTON_PIN      27
#define BUTTON_UP_PIN   16
#define BUTTON_DOWN_PIN 17

#define LED_FREQ 5000
#define LED_RESOLUTION 8
#define PWM_STEP 15

WiFiClientSecure espClient;
PubSubClient mqttClient(espClient);
Preferences prefs;

/* ================= DATA ================= */
struct SystemStatus {
  char mode[10];
  uint8_t led[3];
  unsigned long uptime;
};

SystemStatus sys;

/* ================= INTERRUPT ================= */
volatile bool buttonPressed = false;
volatile bool buttonUp = false;
volatile bool buttonDown = false;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

void IRAM_ATTR onButtonPress() {
  portENTER_CRITICAL_ISR(&mux);
  buttonPressed = true;
  portEXIT_CRITICAL_ISR(&mux);
}

void IRAM_ATTR onButtonUp() {
  buttonUp = true;
}

void IRAM_ATTR onButtonDown() {
  buttonDown = true;
}

/* ================= WIFI (NON BLOCKING) ================= */
void setupWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("[WIFI] Starting (non blocking)");
}

/* ================= MQTT CALLBACK ================= */
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  StaticJsonDocument<256> doc;
  if (deserializeJson(doc, payload, length)) return;
  if (strcmp(topic, mqtt_control_topic) != 0) return;

  if (doc.containsKey("mode")) {
    strcpy(sys.mode, doc["mode"]);
  }

  if (strcmp(sys.mode, "MANUAL") == 0) {
    if (doc.containsKey("led1")) sys.led[0] = doc["led1"];
    if (doc.containsKey("led2")) sys.led[1] = doc["led2"];
    if (doc.containsKey("led3")) sys.led[2] = doc["led3"];
  }

  prefs.putString("mode", sys.mode);
  prefs.putBytes("led", sys.led, 3);

  Serial.println("[MQTT] CONTROL RECEIVED");
}

/* ================= MQTT RECONNECT ================= */
void reconnectMQTT() {
  static unsigned long lastTry = 0;
  if (millis() - lastTry < 5000) return;
  lastTry = millis();

  if (WiFi.status() != WL_CONNECTED) return;

  if (!mqttClient.connected()) {
    if (mqttClient.connect("ESP32-UAS", mqtt_user, mqtt_pass)) {
      mqttClient.subscribe(mqtt_control_topic);
      Serial.println("[MQTT] CONNECTED");
    }
  }
}

/* ================= TASK INPUT ================= */
void TaskInput(void *pv) {
  for (;;) {

    if (buttonPressed) {
      portENTER_CRITICAL(&mux);
      buttonPressed = false;
      portEXIT_CRITICAL(&mux);

      if (strcmp(sys.mode, "AUTO") == 0)
        strcpy(sys.mode, "MANUAL");
      else
        strcpy(sys.mode, "AUTO");

      prefs.putString("mode", sys.mode);
      Serial.print("[MODE] ");
      Serial.println(sys.mode);
    }

    if (strcmp(sys.mode, "MANUAL") == 0) {

      if (buttonUp) {
        buttonUp = false;
        for (int i = 0; i < 3; i++)
          sys.led[i] = min(255, sys.led[i] + PWM_STEP);

        prefs.putBytes("led", sys.led, 3);
      }

      if (buttonDown) {
        buttonDown = false;
        for (int i = 0; i < 3; i++)
          sys.led[i] = max(0, sys.led[i] - PWM_STEP);

        prefs.putBytes("led", sys.led, 3);
      }
    }

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

/* ================= TASK OUTPUT ================= */
void TaskOutput(void *pv) {
  unsigned long lastBlink = 0;
  bool ledState = false;

  for (;;) {
    if (strcmp(sys.mode, "AUTO") == 0) {
      if (millis() - lastBlink >= 500) {
        lastBlink = millis();
        ledState = !ledState;
      }
      uint8_t value = ledState ? 255 : 0;
      ledcWrite(LED1_PIN, value);
      ledcWrite(LED2_PIN, value);
      ledcWrite(LED3_PIN, value);
    } else {
      ledcWrite(LED1_PIN, sys.led[0]);
      ledcWrite(LED2_PIN, sys.led[1]);
      ledcWrite(LED3_PIN, sys.led[2]);
    }

    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}

/* ================= TASK MQTT ================= */
void TaskMQTT(void *pv) {
  StaticJsonDocument<256> doc;
  char buffer[256];

  for (;;) {
    reconnectMQTT();
    mqttClient.loop();

    sys.uptime = millis();

    doc.clear();
    doc["device"] = "ESP32";
    doc["mode"] = sys.mode;
    doc["uptime_ms"] = sys.uptime;

    JsonArray leds = doc.createNestedArray("led_pwm");
    leds.add(sys.led[0]);
    leds.add(sys.led[1]);
    leds.add(sys.led[2]);

    // === SELALU SERIALIZE & PRINT ===
    serializeJson(doc, buffer);
    Serial.println(buffer);

    // === PUBLISH HANYA JIKA ONLINE ===
    if (mqttClient.connected()) {
      mqttClient.publish(mqtt_topic, buffer);
    }

    vTaskDelay(2000 / portTICK_PERIOD_MS);
  }
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUTTON_UP_PIN, INPUT_PULLUP);
  pinMode(BUTTON_DOWN_PIN, INPUT_PULLUP);

  attachInterrupt(BUTTON_PIN, onButtonPress, FALLING);
  attachInterrupt(BUTTON_UP_PIN, onButtonUp, FALLING);
  attachInterrupt(BUTTON_DOWN_PIN, onButtonDown, FALLING);

  ledcAttach(LED1_PIN, LED_FREQ, LED_RESOLUTION);
  ledcAttach(LED2_PIN, LED_FREQ, LED_RESOLUTION);
  ledcAttach(LED3_PIN, LED_FREQ, LED_RESOLUTION);

  prefs.begin("config", false);
  strcpy(sys.mode, prefs.getString("mode", "AUTO").c_str());
  prefs.getBytes("led", sys.led, 3);

  setupWiFi();
  espClient.setInsecure();

  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);

  xTaskCreate(TaskInput, "Input", 2048, NULL, 2, NULL);
  xTaskCreate(TaskOutput, "Output", 2048, NULL, 1, NULL);
  xTaskCreate(TaskMQTT, "MQTT", 4096, NULL, 1, NULL);

  Serial.println("[SYSTEM] READY");
}

void loop() {}