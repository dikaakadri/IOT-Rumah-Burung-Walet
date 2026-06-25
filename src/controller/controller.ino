/*******************************************************
  ESP32 CONTROLLER FINAL (FIX IDF 5.x)
  - MANUAL ONLY
  - AUTO OFF SAFETY TIMER (GROUP BASED)
  - WATCHDOG (ESP32 CORE BARU)
  - AUTO RECONNECT WIFI & BLYNK
  - STATUS LED BLYNK (OPTIMIZED - NO SPAM)
  - SAVE TIMER SETTING (POWER LOSS SAFE)
*******************************************************/

#define BLYNK_TEMPLATE_ID "TMPL68b8qsHka"
#define BLYNK_TEMPLATE_NAME "CONTROLLER RBW"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <esp_task_wdt.h>
#include <Preferences.h>   // ✅ TAMBAHAN

/* ================= WIFI ================= */
char auth[] = "IsxINZGhfq3J6PHU6KYztq2xPj8s4AGO";
char ssid[] = "JAN DITANYO";
char pass[] = "gasankecil1976";

/* ================= PIN ================= */
// SSR MIST (ACTIVE HIGH)
#define SSR_MIST1 26
#define SSR_MIST2 33

// RELAY EXHAUST (ACTIVE LOW)
#define EX1 13
#define EX2 14
#define RELAY_ON  LOW
#define RELAY_OFF HIGH

/* ================= VIRTUAL PIN ================= */
// Manual control
#define VP_EX1     V1
#define VP_EX2     V2
#define VP_MIST1   V3
#define VP_MIST2   V4

// Auto-off timer (MENIT) - GROUP
#define VP_MIST_TIMER V60
#define VP_EX_TIMER   V61

// STATUS LED
#define VP_LED_EX1    V11
#define VP_LED_EX2    V12
#define VP_LED_MIST1  V13
#define VP_LED_MIST2  V14

/* ================= AUTO OFF ================= */
unsigned long mistAutoOffMin = 60;
unsigned long exAutoOffMin   = 60;

unsigned long mistStartTime = 0;
unsigned long exStartTime   = 0;

// GROUP STATUS
bool mistGroupActive = false;
bool exGroupActive   = false;

/* ================= NVS ================= */
Preferences prefs;

/* ================= LED CACHE (ANTI SPAM) ================= */
int lastLedEX1   = -1;
int lastLedEX2   = -1;
int lastLedMIST1 = -1;
int lastLedMIST2 = -1;

/* ================= WATCHDOG ================= */
#define WDT_TIMEOUT 15

/* ================= SAVE TIMER ================= */
void saveTimerSetting() {
  prefs.begin("timer", false);
  prefs.putULong("mistMin", mistAutoOffMin);
  prefs.putULong("exMin",   exAutoOffMin);
  prefs.end();
  Serial.println("💾 Timer setting tersimpan");
}

/* ================= LOAD TIMER ================= */
void loadTimerSetting() {
  prefs.begin("timer", true);
  mistAutoOffMin = prefs.getULong("mistMin", mistAutoOffMin);
  exAutoOffMin   = prefs.getULong("exMin",   exAutoOffMin);
  prefs.end();
  Serial.println("📥 Timer setting dimuat");
}

/* ================= FUNCTION ================= */
void mistManualControl(int pin, bool on) {
  digitalWrite(pin, on ? HIGH : LOW);

  if (on) {
    mistGroupActive = true;
    if (mistStartTime == 0) mistStartTime = millis();
  }

  if (!on) {
    if (digitalRead(SSR_MIST1) == LOW && digitalRead(SSR_MIST2) == LOW) {
      mistGroupActive = false;
      mistStartTime = 0;
    }
  }
}

void exhaustManualControl(int pin, bool on) {
  digitalWrite(pin, on ? RELAY_ON : RELAY_OFF);

  if (on) {
    exGroupActive = true;
    if (exStartTime == 0) exStartTime = millis();
  }

  if (digitalRead(EX1) == RELAY_OFF && digitalRead(EX2) == RELAY_OFF) {
    exGroupActive = false;
    exStartTime = 0;
  }
}

void reconnectBlynk() {
  if (!Blynk.connected()) {
    Blynk.connect(5000);
  }
}

/* ================= BLYNK CALLBACK ================= */
// MANUAL CONTROL
BLYNK_WRITE(VP_MIST1) { mistManualControl(SSR_MIST1, param.asInt()); }
BLYNK_WRITE(VP_MIST2) { mistManualControl(SSR_MIST2, param.asInt()); }
BLYNK_WRITE(VP_EX1)   { exhaustManualControl(EX1, param.asInt()); }
BLYNK_WRITE(VP_EX2)   { exhaustManualControl(EX2, param.asInt()); }

// TIMER SETTING (GROUP)
BLYNK_WRITE(VP_MIST_TIMER) {
  mistAutoOffMin = param.asInt();
  saveTimerSetting();
}

BLYNK_WRITE(VP_EX_TIMER) {
  exAutoOffMin = param.asInt();
  saveTimerSetting();
}

/* ================= SETUP ================= */
void setup() {
  Serial.begin(115200);

  pinMode(SSR_MIST1, OUTPUT);
  pinMode(SSR_MIST2, OUTPUT);
  pinMode(EX1, OUTPUT);
  pinMode(EX2, OUTPUT);

  digitalWrite(SSR_MIST1, LOW);
  digitalWrite(SSR_MIST2, LOW);
  digitalWrite(EX1, RELAY_OFF);
  digitalWrite(EX2, RELAY_OFF);

  loadTimerSetting();   // ✅ LOAD SAAT BOOT

  /* WATCHDOG */
  esp_task_wdt_config_t wdt_config = {
    .timeout_ms = WDT_TIMEOUT * 1000,
    .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
    .trigger_panic = true
  };
  esp_task_wdt_init(&wdt_config);
  esp_task_wdt_add(NULL);

  Blynk.begin(auth, ssid, pass);
}

/* ================= LOOP ================= */
void loop() {
  esp_task_wdt_reset();

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    delay(1000);
    return;
  }

  reconnectBlynk();
  Blynk.run();

  unsigned long now = millis();

  /* ===== AUTO OFF MIST (GROUP) ===== */
  if (mistGroupActive && mistAutoOffMin > 0 && mistStartTime > 0 &&
      now - mistStartTime >= mistAutoOffMin * 60000UL) {

    digitalWrite(SSR_MIST1, LOW);
    digitalWrite(SSR_MIST2, LOW);
    mistGroupActive = false;
    mistStartTime = 0;

    Blynk.logEvent("auto_off", "⏱️ Semua MIST dimatikan otomatis");
  }

  /* ===== AUTO OFF EXHAUST (GROUP) ===== */
  if (exGroupActive && exAutoOffMin > 0 && exStartTime > 0 &&
      now - exStartTime >= exAutoOffMin * 60000UL) {

    digitalWrite(EX1, RELAY_OFF);
    digitalWrite(EX2, RELAY_OFF);
    exGroupActive = false;
    exStartTime = 0;

    Blynk.logEvent("auto_off", "⏱️ Semua EXHAUST dimatikan otomatis");
  }

  /* ===== STATUS LED (OPTIMIZED) ===== */
  int ledEX1   = (digitalRead(EX1) == RELAY_ON) ? 255 : 0;
  int ledEX2   = (digitalRead(EX2) == RELAY_ON) ? 255 : 0;
  int ledMIST1 = (digitalRead(SSR_MIST1) == HIGH) ? 255 : 0;
  int ledMIST2 = (digitalRead(SSR_MIST2) == HIGH) ? 255 : 0;

  if (ledEX1 != lastLedEX1) {
    Blynk.virtualWrite(VP_LED_EX1, ledEX1);
    lastLedEX1 = ledEX1;
  }

  if (ledEX2 != lastLedEX2) {
    Blynk.virtualWrite(VP_LED_EX2, ledEX2);
    lastLedEX2 = ledEX2;
  }

  if (ledMIST1 != lastLedMIST1) {
    Blynk.virtualWrite(VP_LED_MIST1, ledMIST1);
    lastLedMIST1 = ledMIST1;
  }

  if (ledMIST2 != lastLedMIST2) {
    Blynk.virtualWrite(VP_LED_MIST2, ledMIST2);
    lastLedMIST2 = ledMIST2;
  }
}
