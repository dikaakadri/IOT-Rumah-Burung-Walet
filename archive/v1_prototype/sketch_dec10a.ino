/*******************************************************
  ESP32 SENSOR
  - 1x BME280
  - Kirim Suhu & Humidity ke Blynk
  - I2C DEFAULT ESP32 (SDA 21, SCL 22)
*******************************************************/

/* ===================== BLYNK ===================== */
#define BLYNK_TEMPLATE_ID   "TMPL66y0EiiJZ"
#define BLYNK_TEMPLATE_NAME "IOT RBW"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <Adafruit_BME280.h>

/* ===================== WIFI ===================== */
char auth[] = "R-HQJV70gzMuUQ-tit02awZMqgh8BHdT";
char ssid[] = "JAN DITANYO";
char pass[] = "gasankecil1976";

/* ===================== I2C ===================== */
// DEFAULT ESP32
#define SDA_PIN 21
#define SCL_PIN 22
#define BME_ADDR 0x76   // ganti 0x77 jika modulmu berbeda

/* ===================== VIRTUAL PIN ===================== */
#define VP_TEMP  V20
#define VP_HUM   V21

/* ===================== SENSOR ===================== */
Adafruit_BME280 bme;

/* ===================== TIMER ===================== */
unsigned long lastReadMillis = 0;
const unsigned long SENSOR_INTERVAL = 3000;

/* ===================== SETUP ===================== */
void setup() {
  Serial.begin(115200);

  // I2C DEFAULT
  Wire.begin(SDA_PIN, SCL_PIN);

  if (!bme.begin(BME_ADDR)) {
    Serial.println("❌ BME280 tidak terdeteksi!");
    while (1);
  }
  Serial.println("✅ BME280 terdeteksi");

  Blynk.begin(auth, ssid, pass);
}

/* ===================== LOOP ===================== */
void loop() {
  Blynk.run();

  if (millis() - lastReadMillis >= SENSOR_INTERVAL) {
    lastReadMillis = millis();

    float temperature = bme.readTemperature();
    float humidity    = bme.readHumidity();

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.print(" °C | Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    Blynk.virtualWrite(VP_TEMP, temperature);
    Blynk.virtualWrite(VP_HUM, humidity);
  }
}
