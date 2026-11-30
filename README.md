# Challenge: Sistem Kontrol Jarak Jauh dengan Node-RED + EMQX + Wokwi

Tugas mata kuliah **Pemrograman Internet of Things (TIF1504)**.

| | |
|---|---|
| **Nama** | Almas Yuri Aprilian |
| **NIM** | 2410020106 |
| **Kelas** | SI 5A Reg BJB |

## Deskripsi

Dashboard Node-RED dipakai sebagai antarmuka kontrol jarak jauh untuk perangkat IoT simulasi (ESP32 di Wokwi) melalui broker MQTT publik EMQX. Sistem menerapkan komunikasi dua arah:

- **Uplink (monitoring):** suhu DHT22, status aktuator, dan alarm dikirim dari ESP32 ke dashboard.
- **Downlink (kontrol):** perintah dari dashboard diterima ESP32 dan dijalankan pada LED, PWM, buzzer, dan servo.
- **Feedback status:** setiap perintah dibalas ESP32 dengan status terbaru yang ditampilkan di dashboard.

## Teknologi

- ESP32 (simulasi [Wokwi](https://wokwi.com)), DHT22, LED, buzzer, servo
- Broker MQTT: `broker.emqx.io`, port `1883` (tanpa TLS)
- Node-RED + `node-red-dashboard`
- Library Arduino: `PubSubClient`, `DHT sensor library`, `Adafruit Unified Sensor`, `ESP32Servo` (Level 3)

## Level yang dikerjakan

| Level | Fitur | Link Wokwi |
|---|---|---|
| **1 - Dasar** | Suhu DHT22 tiap 5 detik, `ui_gauge` 0-50 °C, `ui_switch` LED (GPIO 2), status LED di `ui_text` | [Buka project](https://wokwi.com/projects/482084640320841729) |
| **2 - Menengah** | Level 1 + `ui_slider` PWM 0-255, notifikasi merah saat suhu > 35 °C, alarm dari ESP32 | [Buka project](https://wokwi.com/projects/482085721036080129) |
| **3 - Lanjutan (Bonus)** | Level 2 + buzzer (GPIO 4), servo (GPIO 13), mode AUTO/MANUAL, status semua aktuator | [Buka project](https://wokwi.com/projects/482085912994761729) |

## Video demo

| Level | Link |
|---|---|
| Level 1 | [Google Drive](https://drive.google.com/file/d/1fNcjT2uShVSbcXfJU_sMTTBSS5FUXkNS/view?usp=sharing) |
| Level 2 | [Google Drive](https://drive.google.com/file/d/11FBhMOvXia_GJl33nkPoxBpJZkTf92pQ/view?usp=sharing) |
| Level 3 | [Google Drive](https://drive.google.com/file/d/1b9HXxYqMYcXTF4KH8FaQGshKUfhlRKsF/view?usp=sharing) |

## Struktur repository

```
.
├── README.md
├── Laporan_Challenge_2410020106.docx
├── level1/
│   ├── sketch_level1.ino
│   ├── diagram_level1.json
│   ├── flow_level1.json
│   └── screenshot/
├── level2/
│   ├── sketch_level2.ino
│   ├── diagram_level2.json
│   ├── flow_level2.json
│   └── screenshot/
└── level3/
    ├── sketch_level3.ino
    ├── diagram_level3.json
    ├── flow_level3.json
    └── screenshot/
```

| Berkas | Keterangan |
|---|---|
| `sketch_levelX.ino` | Kode ESP32 (Arduino) untuk Wokwi |
| `diagram_levelX.json` | Rangkaian Wokwi |
| `flow_levelX.json` | Ekspor flow Node-RED |
| `screenshot/` | Screenshot Serial Monitor dan dashboard |
| `Laporan_Challenge_2410020106.docx` | Laporan lengkap (arsitektur, topik MQTT, screenshot, kendala, link Wokwi) |

## Topik MQTT

Semua topik memakai prefiks `iot/2410020106/`.

| Fungsi | Topik | Arah | Payload | Level |
|---|---|---|---|---|
| Suhu | `iot/2410020106/sensor/suhu` | ESP32 → Dashboard | angka (mis. `28.0`) | 1 |
| Kontrol LED | `iot/2410020106/aktuator/led` | Dashboard → ESP32 | `ON` / `OFF` | 1 |
| Status LED | `iot/2410020106/status/led` | ESP32 → Dashboard | `ON` / `OFF` | 1 |
| Kontrol PWM | `iot/2410020106/aktuator/pwm` | Dashboard → ESP32 | `0` - `255` | 2 |
| Status PWM | `iot/2410020106/status/pwm` | ESP32 → Dashboard | `0` - `255` | 2 |
| Alarm suhu | `iot/2410020106/alarm/suhu` | ESP32 → Dashboard | `ALARM` / `NORMAL` | 2 |
| Mode | `iot/2410020106/mode` | Dashboard → ESP32 | `AUTO` / `MANUAL` | 3 |
| Status mode | `iot/2410020106/status/mode` | ESP32 → Dashboard | `AUTO` / `MANUAL` | 3 |
| Kontrol buzzer | `iot/2410020106/aktuator/buzzer` | Dashboard → ESP32 | `ON` / `OFF` | 3 |
| Status buzzer | `iot/2410020106/status/buzzer` | ESP32 → Dashboard | `ON` / `OFF` | 3 |
| Kontrol servo | `iot/2410020106/aktuator/servo` | Dashboard → ESP32 | `0` - `180` | 3 |
| Status servo | `iot/2410020106/status/servo` | ESP32 → Dashboard | `0` - `180` | 3 |

## Cara menjalankan

### 1. Simulasi ESP32 di Wokwi

1. Buat project baru **ESP32 (Arduino)** di [wokwi.com](https://wokwi.com), atau buka link Wokwi di tabel di atas.
2. Tempel isi `sketch_levelX.ino` ke tab `sketch.ino` dan isi `diagram_levelX.json` ke tab `diagram.json`.
3. Buat file `libraries.txt` dengan isi:
   ```
   PubSubClient
   DHT sensor library
   Adafruit Unified Sensor
   ESP32Servo
   ```
   (`ESP32Servo` hanya diperlukan untuk Level 3.)
4. Klik **Run**. Serial Monitor harus menampilkan koneksi WiFi dan MQTT berhasil, lalu `Publish suhu -> ...` tiap 5 detik.

### 2. Dashboard Node-RED

1. Jalankan Node-RED dengan perintah `node-red`, lalu buka `http://localhost:1880`.
2. Menu ☰ → **Import** → pilih `flow_levelX.json` → **Import**, lalu klik **Deploy**.
3. Buka dashboard di `http://localhost:1880/ui` dan pilih tab **Challenge Level X** lewat menu ☰.

### 3. Pengujian

- Ubah suhu pada DHT22 di Wokwi, dan gauge di dashboard ikut berubah.
- **Level 1:** switch LED ON/OFF, LED di Wokwi menyala/padam, dan Status LED berubah.
- **Level 2:** geser slider PWM untuk mengubah kecerahan LED. Naikkan suhu ke 36 °C untuk memicu alarm.
- **Level 3:** ubah mode AUTO/MANUAL. Pada mode MANUAL, buzzer dan servo dikontrol dari dashboard. Pada mode AUTO dengan suhu > 35 °C, buzzer menyala dan servo ke 90°.

> Jalankan satu level pada satu waktu. Hentikan simulasi level sebelumnya sebelum menjalankan level berikutnya agar tidak ada dua ESP32 yang mengirim ke topik yang sama.
