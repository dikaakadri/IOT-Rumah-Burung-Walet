/*******************************************************
  ESP32 SENSOR FINAL (NO STATUS)
  - 1x BME280
  - NOTIF ONLY (NO AUTO CONTROL)
  - 2 THRESHOLD (ON / OFF - HYSTERESIS)
  - AUTO RECONNECT WIFI + BLYNK
  - AUTO RETRY SENSOR
  - SAVE THRESHOLD (FLASH / POWER LOSS SAFE)
*******************************************************/

#define BLYNK_TEMPLATE_ID "TMPL6ftyVqe9o"
#define BLYNK_TEMPLATE_NAME "SENSOR RBW"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <Preferences.h>          // ✅ TAMBAHAN

/* ===================== WIFI ===================== */
char auth[] = "KIEnIYFIWRu5WSDONV9zSxvBmIoxcA16";
char ssid[] = "JAN DITANYO";
char pass[] = "gasankecil1976";

/* ===================== I2C ===================== */
#define SDA_PIN 21
#define SCL_PIN 22
#define BME_ADDR 0x76

Adafruit_BME280 bme;
bool sensorReady = false;

/* ===================== NVS ===================== */
Preferences prefs;

/* ===================== TIMER ===================== */
unsigned long lastReadMillis = 0;
const unsigned long READ_INTERVAL = 60000;

/* ===================== DATA ===================== */
float temperature = 0;
float humidity    = 0;

/* ===================== THRESHOLD DEFAULT ===================== */
float tempOn  = 32.0;
float tempOff = 30.0;
float humOn   = 78.0;
float humOff  = 85.0;

/* ===================== NOTIF FLAG ===================== */
bool tempAlertOnSent = false;
bool humAlertOnSent  = false;

/* ===================== VIRTUAL PIN ===================== */
#define VP_TEMP       V20
#define VP_HUM        V21
#define VP_TEMP_ON    V22
#define VP_TEMP_OFF   V23
#define VP_HUM_ON     V24
#define VP_HUM_OFF    V25

/* ===================== SAVE THRESHOLD ===================== */
void saveThreshold() {
  prefs.begin("sensor", false);
  prefs.putFloat("tempOn",  tempOn);
  prefs.putFloat("tempOff", tempOff);
  prefs.putFloat("humOn",   humOn);
  prefs.putFloat("humOff",  humOff);
  prefs.end();
  Serial.println("💾 Threshold tersimpan");
}

/* ===================== LOAD THRESHOLD ===================== */
void loadThreshold() {
  prefs.begin("sensor", true);
  tempOn  = prefs.getFloat("tempOn",  tempOn);
  tempOff = prefs.getFloat("tempOff", tempOff);
  humOn   = prefs.getFloat("humOn",   humOn);
  humOff  = prefs.getFloat("humOff",  humOff);
  prefs.end();
  Serial.println("📥 Threshold dimuat");
}

/* ===================== BLYNK WRITE ===================== */
BLYNK_WRITE(VP_TEMP_ON)  {
  tempOn = param.asFloat();
  saveThreshold();
}

BLYNK_WRITE(VP_TEMP_OFF) {
  tempOff = param.asFloat();
  saveThreshold();
}

BLYNK_WRITE(VP_HUM_ON)   {
  humOn = param.asFloat();
  saveThreshold();
}

BLYNK_WRITE(VP_HUM_OFF)  {
  humOff = param.asFloat();
  saveThreshold();
}

/* ===================== CONNECT BLYNK ===================== */
void connectBlynk() {
  if (!Blynk.connected()) {
    Serial.println("🔄 Reconnecting Blynk...");
    Blynk.connect();
  }
}

/* ===================== SENSOR INIT ===================== */
void initSensor() {
  if (!sensorReady) {
    sensorReady = bme.begin(BME_ADDR);
    if (sensorReady)
      Serial.println("✅ BME280 terdeteksi");
    else
      Serial.println("❌ BME280 tidak terdeteksi, retry...");
  }
}

/* ===================== SETUP ===================== */
void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);

  loadThreshold();                 // ✅ LOAD SAAT BOOT
  Blynk.begin(auth, ssid, pass);
  initSensor();
}

/* ===================== LOOP ===================== */
void loop() {
  Blynk.run();
  connectBlynk();

  if (millis() - lastReadMillis >= READ_INTERVAL) {
    lastReadMillis = millis();

    initSensor();
    if (!sensorReady) return;

    temperature = bme.readTemperature();
    humidity    = bme.readHumidity();

    Blynk.virtualWrite(VP_TEMP, temperature);
    Blynk.virtualWrite(VP_HUM, humidity);

    /* ===== SUHU ===== */
    if (temperature >= tempOn && !tempAlertOnSent) {
      Blynk.logEvent("temp_on", "🔥🔥🔥 Suhu tinggi! Hidupkan Kipas 🔥🔥🔥");
      tempAlertOnSent = true;
    }
    if (temperature <= tempOff && tempAlertOnSent) {
      Blynk.logEvent("temp_off", "✅✅✅ Suhu normal, Kipas bisa dimatikan ✅✅✅");
      tempAlertOnSent = false;
    }

    /* ===== HUMIDITY ===== */
    if (humidity <= humOn && !humAlertOnSent) {
      Blynk.logEvent("hum_on", "💧💧💧 Kelembapan rendah! Hidupkan Embun 💧💧💧");
      humAlertOnSent = true;
    }
    if (humidity >= humOff && humAlertOnSent) {
      Blynk.logEvent("hum_off", "✅✅✅ Kelembapan normal, Embun bisa dimatikan ✅✅✅");
      humAlertOnSent = false;
    }
  }
}
