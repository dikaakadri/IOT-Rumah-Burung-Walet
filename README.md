# 🏠 IOT Rumah Burung Walet
### Smart Environment Monitoring & Control System for Swiftlet Farms

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif" />
  <img src="https://img.shields.io/badge/Blynk-IoT%20Platform-green?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Sensor-BME280-orange?style=for-the-badge" />
  <img src="https://img.shields.io/badge/Language-Arduino%20C%2B%2B-lightgrey?style=for-the-badge&logo=arduino" />
  <img src="https://img.shields.io/badge/License-MIT-yellow?style=for-the-badge" />
</p>

---

## 📖 About

**IOT RBW** is an ESP32-based IoT system designed to monitor and control the **temperature and humidity** inside a **swiftlet (burung walet) farm house**. It uses the **Blynk IoT platform** to allow remote monitoring and control from a smartphone.

The system consists of **two separate ESP32 units**:

| Unit | Role |
|------|------|
| 🌡️ **Sensor Node** | Reads temperature & humidity via BME280, sends data and threshold alerts to Blynk |
| 🎛️ **Controller Node** | Controls misting machines (SSR) and exhaust fans (relay) via manual Blynk buttons |

---

## ✨ Features

- 📡 **Real-time monitoring** — Temperature & humidity sent to Blynk every 60 seconds
- 🔔 **Smart alerts** — Push notifications when temperature or humidity crosses configurable thresholds
- 🕹️ **Remote manual control** — Control mist machines and exhaust fans from your phone anywhere
- ⏱️ **Auto-off safety timer** — Automatically shuts off devices after a set duration (group-based)
- 💾 **Non-volatile storage** — Timer and threshold settings saved to flash (survive power loss)
- 🐕 **Watchdog timer** — Automatically resets the controller ESP32 if it freezes
- 🔄 **Auto-reconnect** — Both nodes automatically reconnect to WiFi and Blynk if the connection drops
- 🔁 **Sensor auto-retry** — BME280 sensor re-initializes automatically if it fails to start

---

## 🏗️ System Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    Blynk Cloud                          │
│          (dashboard, alerts, virtual pins)              │
└────────────────────┬────────────────┬───────────────────┘
                     │                │
         ┌───────────▼───┐    ┌───────▼───────────┐
         │  SENSOR Node  │    │ CONTROLLER Node   │
         │   (ESP32)     │    │    (ESP32)        │
         │               │    │                   │
         │  BME280 ──────│    │  SSR MIST 1 & 2   │
         │  reads temp & │    │  RELAY EX 1 & 2   │
         │  humidity     │    │                   │
         └───────────────┘    └───────────────────┘
```

> The two nodes are **independent Blynk devices** with separate templates and auth tokens. The controller operates in **manual mode only** — alerts are handled by the sensor node.

---

## 🔧 Hardware Requirements

### Sensor Node
| Component | Specification |
|-----------|--------------|
| Microcontroller | ESP32 (any variant) |
| Sensor | BME280 (Temperature & Humidity) |
| Connection | I2C — SDA: GPIO 21, SCL: GPIO 22 |
| I2C Address | `0x76` (change to `0x77` if needed) |

### Controller Node
| Component | Specification |
|-----------|--------------|
| Microcontroller | ESP32 (any variant) |
| Mist output | 2× SSR (Solid State Relay), **Active HIGH** |
| Exhaust output | 2× Relay module, **Active LOW** |
| SSR MIST1 Pin | GPIO 26 |
| SSR MIST2 Pin | GPIO 33 |
| Relay EX1 Pin | GPIO 13 |
| Relay EX2 Pin | GPIO 14 |

---

## 📱 Blynk Virtual Pin Map

### Sensor Node — Template: `SENSOR RBW` (`TMPL6ftyVqe9o`)
| Pin | Widget | Direction | Description |
|-----|--------|-----------|-------------|
| V20 | Value Display | ESP32 → App | Current temperature (°C) |
| V21 | Value Display | ESP32 → App | Current humidity (%) |
| V22 | Slider / Input | App → ESP32 | Temperature threshold ON (default: 32°C) |
| V23 | Slider / Input | App → ESP32 | Temperature threshold OFF (default: 30°C) |
| V24 | Slider / Input | App → ESP32 | Humidity threshold ON (default: 78%) |
| V25 | Slider / Input | App → ESP32 | Humidity threshold OFF (default: 85%) |

### Controller Node — Template: `CONTROLLER RBW` (`TMPL68b8qsHka`)
| Pin | Widget | Direction | Description |
|-----|--------|-----------|-------------|
| V1  | Button | App → ESP32 | Manual ON/OFF — Exhaust Fan 1 |
| V2  | Button | App → ESP32 | Manual ON/OFF — Exhaust Fan 2 |
| V3  | Button | App → ESP32 | Manual ON/OFF — Mist Machine 1 |
| V4  | Button | App → ESP32 | Manual ON/OFF — Mist Machine 2 |
| V11 | LED | ESP32 → App | Status indicator — Exhaust 1 |
| V12 | LED | ESP32 → App | Status indicator — Exhaust 2 |
| V13 | LED | ESP32 → App | Status indicator — Mist 1 |
| V14 | LED | ESP32 → App | Status indicator — Mist 2 |
| V60 | Slider / Input | App → ESP32 | Auto-off timer for Mist group (minutes) |
| V61 | Slider / Input | App → ESP32 | Auto-off timer for Exhaust group (minutes) |

---

## 🚀 Getting Started

### Prerequisites
- [Arduino IDE](https://www.arduino.cc/en/software) (v1.8+ or v2.x)
- [Blynk app](https://blynk.io/) (iOS / Android)
- A Blynk account with two device templates created

### 1. Install Board Package
In Arduino IDE → Preferences → Additional Board URLs, add:
```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```
Then go to **Tools → Board → Boards Manager** and install **esp32 by Espressif Systems** (version ≥ 2.0 required for IDF 5.x compatibility).

### 2. Install Libraries
In Arduino IDE → **Sketch → Include Library → Manage Libraries**, install:

| Library | Author |
|---------|--------|
| Blynk | Volodymyr Shymanskyy |
| Adafruit BME280 Library | Adafruit |
| Adafruit Unified Sensor | Adafruit |

### 3. Configure Your Credentials
Open each `.ino` file and update the following:

```cpp
// WiFi
char ssid[] = "YOUR_WIFI_SSID";
char pass[] = "YOUR_WIFI_PASSWORD";

// Blynk Auth Token (get from Blynk app → Device Info)
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";
```

Also update the Blynk template defines:
```cpp
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
```

### 4. Upload Firmware
1. Connect your ESP32 via USB
2. Select board: **Tools → Board → ESP32 Dev Module**
3. Select the correct COM port
4. Open and upload:
   - **Sensor**: `src/sensor/sensor.ino`
   - **Controller**: `src/controller/controller.ino`

---

## 📁 Project Structure

```
IOT-Rumah-Burung-Walet/
├── src/
│   ├── controller/
│   │   └── controller.ino        # Controller firmware (active)
│   └── sensor/
│       └── sensor.ino            # Sensor firmware (active)
├── archive/
│   ├── v1_prototype/             # Early prototype (basic sensor only)
│   ├── v2/                       # Version 2 drafts
│   └── revisi/                   # Revision history files
├── CLAUDE.md                     # Developer documentation
├── .gitignore
└── README.md
```

---

## ⚙️ How It Works

### Alert Logic (Sensor Node)
```
Temperature >= 32°C  →  🔔 Alert: "Turn ON exhaust fan"
Temperature <= 30°C  →  ✅ Alert: "Exhaust fan can be turned OFF"

Humidity <= 78%      →  🔔 Alert: "Turn ON mist machine"
Humidity >= 85%      →  ✅ Alert: "Mist machine can be turned OFF"
```
> These thresholds use **hysteresis** to prevent rapid repeated alerts.

### Auto-Off Timer (Controller Node)
When any device in a group is turned on, a timer starts. After the configured duration (default: 60 minutes), the **entire group** is automatically shut off and a Blynk event is logged.

---

## 🛡️ Safety & Reliability

| Feature | Description |
|---------|-------------|
| **Watchdog Timer** | Resets ESP32 if the loop freezes for > 15 seconds |
| **NVS Storage** | Settings persist across reboots and power cuts |
| **Group Auto-off** | Prevents devices from running indefinitely |
| **Anti-spam LED** | Status LEDs only update when state actually changes |
| **Sensor Retry** | BME280 reinitializes automatically on failure |
| **WiFi/Blynk Reconnect** | Automatic reconnection on network disruption |

---

## 🗺️ Roadmap / Future Ideas

- [ ] Automatic mode — controller reacts directly to sensor data
- [ ] Data logging & chart history in Blynk dashboard
- [ ] Anti short-cycle protection for relay switching
- [ ] OTA (Over-the-Air) firmware updates
- [ ] Multiple sensor nodes support

---

## 🤝 Contributing

Contributions are welcome! Feel free to:
- Open an **Issue** for bugs or feature requests
- Submit a **Pull Request** with improvements
- Share your wiring diagrams or Blynk dashboard setups

---

## ⚠️ Security Note

> Do **not** commit your real WiFi credentials or Blynk auth tokens to a public repository.
> Use environment-specific config files or store secrets separately.

---

## 📄 License

This project is open source under the [MIT License](LICENSE).

---

<p align="center">Made with ❤️ for Swiftlet Farmers</p>
