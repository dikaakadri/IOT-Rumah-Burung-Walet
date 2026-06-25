# IOT RBW — CLAUDE.md

Dokumen ini menjelaskan arsitektur, struktur program, dan panduan pengembangan untuk proyek **IOT RBW** — sistem otomasi suhu & kelembapan berbasis ESP32 yang dikendalikan via aplikasi **Blynk**.

---

## Gambaran Umum Sistem

Proyek ini terdiri dari **dua unit ESP32** yang berjalan secara terpisah dan berkomunikasi melalui cloud Blynk:

| Unit | Peran | Template Blynk |
|------|-------|----------------|
| **SENSOR** | Membaca suhu & kelembapan (BME280), mengirim data ke Blynk, mengirim notifikasi threshold | `SENSOR RBW` (`TMPL6ftyVqe9o`) |
| **CONTROLLER** | Mengontrol perangkat output (SSR Mist & Relay Exhaust) secara manual via Blynk | `CONTROLLER RBW` (`TMPL68b8qsHka`) |

> **Arsitektur**: Sensor dan Controller adalah dua device Blynk **terpisah** dengan template dan auth token berbeda. Controller bekerja **manual only** (tidak membaca sensor secara langsung), notifikasi otomatis ditangani oleh unit Sensor.

---

## Struktur Direktori

```
d:\IOT RBW\
├── src/
│   ├── controller/
│   │   └── controller.ino           ← Firmware aktif Controller (versi final)
│   └── sensor/
│       └── sensor.ino               ← Firmware aktif Sensor (versi final)
├── archive/
│   ├── v1_prototype/
│   │   └── sketch_dec10a.ino        ← Prototype awal sensor (basic)
│   ├── v2/
│   │   ├── controller_v2.txt        ← Draft versi 2 Controller
│   │   ├── sensor_v2.txt            ← Draft versi 2 Sensor
│   │   └── revisi_v2.1.txt          ← Revisi v2.1
│   └── revisi/
│       ├── final_auto_iot.txt       ← Versi otomatis (controller + sensor auto)
│       ├── revisi_sebelum_led.txt
│       ├── revisi_hapus_bme.txt
│       ├── revisi_sebelum_short_cycle.txt
│       └── revisi_controller.txt
└── CLAUDE.md
```

> **File aktif yang digunakan**: `src/controller/controller.ino` dan `src/sensor/sensor.ino`.

---

## Hardware

### Unit SENSOR
| Komponen | Detail |
|----------|--------|
| Mikrokontroler | ESP32 |
| Sensor | BME280 (suhu & kelembapan) |
| Protokol Sensor | I2C — SDA: GPIO 21, SCL: GPIO 22 |
| Alamat I2C | `0x76` (ganti ke `0x77` jika modul berbeda) |

### Unit CONTROLLER
| Komponen | Detail |
|----------|--------|
| Mikrokontroler | ESP32 |
| Output 1 | 2x SSR (Solid State Relay) untuk **Mist** — Active HIGH |
| Output 2 | 2x Relay untuk **Exhaust Fan** — Active LOW |
| Pin SSR MIST1 | GPIO 26 |
| Pin SSR MIST2 | GPIO 33 |
| Pin RELAY EX1 | GPIO 13 |
| Pin RELAY EX2 | GPIO 14 |

---

## Koneksi WiFi & Blynk

`cpp
char ssid[] = "JAN DITANYO";
char pass[] = "gasankecil1976";
`

| Unit | Auth Token |
|------|-----------|
| SENSOR | `KIEnIYFIWRu5WSDONV9zSxvBmIoxcA16` |
| CONTROLLER | `IsxINZGhfq3J6PHU6KYztq2xPj8s4AGO` |

> ⚠️ **Penting**: Auth token dan password WiFi tertanam langsung di kode. Jangan commit ke repositori publik.

---

## Peta Virtual Pin Blynk

### SENSOR (TMPL6ftyVqe9o)
| Virtual Pin | Fungsi | Arah |
|-------------|--------|-------|
| V20 | Suhu (°C) | Write ke Blynk |
| V21 | Kelembapan (%) | Write ke Blynk |
| V22 | Threshold suhu ON | Read dari Blynk |
| V23 | Threshold suhu OFF | Read dari Blynk |
| V24 | Threshold humidity ON | Read dari Blynk |
| V25 | Threshold humidity OFF | Read dari Blynk |

### CONTROLLER (TMPL68b8qsHka)
| Virtual Pin | Fungsi | Arah |
|-------------|--------|-------|
| V1  | Manual EX1 (Exhaust 1) | Read dari Blynk |
| V2  | Manual EX2 (Exhaust 2) | Read dari Blynk |
| V3  | Manual MIST1 | Read dari Blynk |
| V4  | Manual MIST2 | Read dari Blynk |
| V11 | Status LED EX1 | Write ke Blynk |
| V12 | Status LED EX2 | Write ke Blynk |
| V13 | Status LED MIST1 | Write ke Blynk |
| V14 | Status LED MIST2 | Write ke Blynk |
| V60 | Timer auto-off MIST (menit) | Read dari Blynk |
| V61 | Timer auto-off EXHAUST (menit) | Read dari Blynk |

---

## Logika Program

### SENSOR — Alur Kerja
1. **Boot**: Load threshold dari NVS (flash), inisialisasi BME280, sambung Blynk.
2. **Loop setiap 60 detik**: Baca suhu & kelembapan, kirim ke Blynk (V20, V21).
3. **Notifikasi suhu**:
   - Suhu >= tempOn (default 32°C) → kirim event `temp_on` ("🔥 Hidupkan Kipas")
   - Suhu <= tempOff (default 30°C) → kirim event `temp_off` ("✅ Kipas bisa dimatikan")
4. **Notifikasi kelembapan**:
   - Humidity <= humOn (default 78%) → kirim event `hum_on` ("💧 Hidupkan Embun")
   - Humidity >= humOff (default 85%) → kirim event `hum_off` ("✅ Embun bisa dimatikan")
5. **Threshold** dapat diubah dari Blynk dan otomatis tersimpan ke NVS (power-loss safe).
6. **Auto-retry**: Jika BME280 tidak terdeteksi saat boot, terus retry setiap siklus loop.

### CONTROLLER — Alur Kerja
1. **Boot**: Load timer setting dari NVS, inisialisasi pin output (semua OFF), sambung Blynk.
2. **Watchdog**: ESP32 Task Watchdog aktif dengan timeout 15 detik (WDT_TIMEOUT).
3. **Manual Control**: Tombol di Blynk (V1–V4) langsung mengontrol SSR/Relay.
4. **Auto-off Timer (Group Based)**:
   - Ketika salah satu MIST dinyalakan, timer grup MIST mulai berjalan.
   - Setelah mistAutoOffMin menit (default 60), **semua** MIST dimatikan otomatis.
   - Berlaku sama untuk grup EXHAUST.
5. **Status LED**: LED virtual di Blynk diperbarui hanya saat ada perubahan status (anti-spam).
6. **Auto-reconnect WiFi & Blynk**: Selalu mencoba reconnect jika koneksi terputus.

---

## Fitur Keselamatan & Keandalan

| Fitur | Unit | Deskripsi |
|-------|------|-----------|
| **Watchdog Timer** | Controller | Reset ESP32 jika loop hang lebih dari 15 detik |
| **NVS / Preferences** | Keduanya | Menyimpan pengaturan ke flash, aman dari mati listrik |
| **Auto-off Timer** | Controller | Mematikan semua perangkat otomatis setelah durasi yang ditentukan |
| **Anti-spam LED** | Controller | Status LED hanya dikirim ke Blynk jika ada perubahan |
| **Sensor Auto-retry** | Sensor | BME280 diinisialisasi ulang jika gagal terdeteksi |
| **Auto-reconnect** | Keduanya | WiFi & Blynk reconnect otomatis jika terputus |

---

## Library yang Digunakan

| Library | Fungsi |
|---------|--------|
| `WiFi.h` | Koneksi WiFi bawaan ESP32 |
| `BlynkSimpleEsp32.h` | Integrasi Blynk IoT Platform |
| `Adafruit_BME280.h` | Driver sensor BME280 |
| `Wire.h` | Komunikasi I2C |
| `Preferences.h` | Penyimpanan ke NVS (Non-Volatile Storage) flash ESP32 |
| `esp_task_wdt.h` | Watchdog Timer (ESP-IDF 5.x API) |

> **Catatan IDF 5.x**: `esp_task_wdt_init()` menggunakan struct `esp_task_wdt_config_t` (bukan signature lama). Pastikan framework Arduino-ESP32 versi >= 2.x yang kompatibel dengan IDF 5.

---

## Riwayat Versi

| Versi | File | Deskripsi |
|-------|------|-----------|
| Prototype | `archive/v1_prototype/sketch_dec10a.ino` | Sensor dasar, kirim suhu & humidity ke Blynk tanpa fitur lain |
| Auto (Otomatis) | `archive/revisi/final_auto_iot.txt` | Controller + Sensor dengan mode AUTO (kontrol berdasarkan threshold & jadwal waktu), anti short-cycle |
| Revisi Controller | `archive/revisi/revisi_controller.txt` | Hapus BME280 dari controller (dipisah ke unit sensor) |
| V2 | `archive/v2/` | Refactor awal pemisahan controller & sensor |
| **Final (Aktif)** | `src/controller/controller.ino` + `src/sensor/sensor.ino` | Controller manual-only + auto-off timer; Sensor hanya notifikasi, dua device Blynk terpisah |

---

## Panduan Upload Firmware

1. Buka **Arduino IDE**.
2. Install library yang dibutuhkan via Library Manager:
   - `Blynk` by Volodymyr Shymanskyy
   - `Adafruit BME280 Library`
   - `Adafruit Unified Sensor`
3. Pilih board: **ESP32 Dev Module** (atau sesuai hardware).
4. Pastikan Board Package **esp32 by Espressif** terinstall (versi >= 2.0 untuk kompatibilitas IDF 5.x).
5. Buka file yang sesuai:
   - Untuk unit Sensor: `src/sensor/sensor.ino`
   - Untuk unit Controller: `src/controller/controller.ino`
6. Upload ke masing-masing ESP32.

---

## Catatan Pengembangan

- **Jangan gabungkan** kode Sensor dan Controller ke satu ESP32 tanpa refactor signifikan — keduanya memiliki template Blynk berbeda.
- **Mode AUTO yang lebih lama** (di `archive/revisi/final_auto_iot.txt`) memiliki fitur kontrol otomatis berdasarkan threshold suhu/humidity dan jadwal jam. Jika ingin mengaktifkan kembali, gunakan file tersebut sebagai referensi.
- **Anti short-cycle** (interval minimum 5 menit antara perubahan relay) tersedia di versi AUTO — pertimbangkan untuk ditambahkan ke versi final jika relay sering switching.
- Threshold dan timer tersimpan di NVS: jika ingin **reset ke default**, panggil `prefs.clear()` sekali saat boot atau ubah key namespace.
