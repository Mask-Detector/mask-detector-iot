# Repositori untuk kode dari Hardware Mask Detector

## 🛡️ IoT Mask Detection Access Control System  
### ESP32-S3-CAM + OLED I2C + Relay + Buzzer + RGB LED

Proyek ini adalah sistem access control berbasis IoT yang dapat **mendeteksi penggunaan masker** menggunakan kamera ESP32-S3-CAM. Ketika pengguna terdeteksi memakai masker, maka sistem akan **membuka kunci pintu secara otomatis** menggunakan relay, mengaktifkan notifikasi buzzer, dan menampilkan status pada OLED. Sistem ini dapat diintegrasikan dengan model YOLOv8 dari Python sebagai mesin deteksinya.

---

## ✅ Fitur Utama
- 🎥 **Capture kamera ESP32-S3-CAM** melalui HTTP (`/capture`)
- 🔐 **Buka pintu otomatis** melalui endpoint `/relay?state=on`
- 🔊 **Notifikasi buzzer** saat pintu terbuka
- 🖥️ **OLED I2C** untuk menampilkan status:
  - “Pintu Terkunci”
  - “Pintu Terbuka”
- 🌈 **RGB LED (common-anode)** sebagai indikator
  - Merah → pintu terkunci
  - Hijau → pintu terbuka
- ⏱️ **Relay auto-OFF setelah 5 detik**
- 📶 HTTP Server ESP32 untuk komunikasi dengan YOLOv8 / aplikasi mobile / web

---

## 🧩 Arsitektur Sistem

                    +----------------------+
                    |   YOLOv8 (Python)    |
                    |  Deteksi Menggunakan |
                    |     Mask Model       |
                    +----------+-----------+
                               |
                               | HTTP Request (/capture, /relay)
                               |
                     +---------v----------+
                     |   ESP32-S3-CAM     |
                     |  - Web Server      |
                     |  - Kamera Capture  |
                     +----+-----+---------+
                          |     |
         +----------------+     +------------------+
         |                                         |
    +----v-----+                             +-----v------+
    |  Relay   |                             |   OLED     |
    | Buka     |                             | Status     |
    | Pintu    |                             | Pintu      |
    +----+-----+                             +-----+------+
         |                                         |
    +----v-------+                         +--------v-------+
    |   Buzzer   |                         | RGB LED         |
    | Notifikasi |                         | (Common Anode)  |
    +------------+                         +------------------+

---

## 🔌 Koneksi Hardware

### ESP32-S3-CAM Pin Mapping
| Fungsi | Pin |
|--------|-----|
| Relay | GPIO 2 |
| Buzzer Pasif | GPIO 42 |
| LED Merah (Common-Anode) | GPIO 48 |
| LED Hijau (Common-Anode) | GPIO 45 |
| OLED SDA | GPIO 21 |
| OLED SCL | GPIO 47 |

### Wiring LED RGB (Common Anode)
Anode (+) → 3.3V
Merah (R) → GPIO 48 + resistor
Hijau (G) → GPIO 45 + resistor

Catatan: LED common-anode aktif dengan nilai PWM rendah (0 = sangat terang, 255 = mati).

---

## 🌐 Endpoint HTTP API

### 1️⃣ Capture Kamera  
GET /capture

Mengembalikan gambar JPEG.

---

### 2️⃣ Nyalakan Relay (Buka Pintu)  
GET /relay?state=on

- Relay aktif 5 detik  
- LED hijau menyala  
- Buzzer berbunyi  
- OLED: “Pintu Terbuka”

---

### 3️⃣ Cek Status Relay  
GET /relay

Response:
Relay ON

atau:
Relay OFF

---

## 📜 Cara Penggunaan
1. Upload kode ke ESP32-S3-CAM.
2. Pastikan WiFi dikonfigurasi di kode:
   ```cpp
   const char* ssid = "nama ssid";
   const char* password = "password";
   
Baca IP Address dari serial monitor.

Buka di browser:

  - Untuk membuka pintu:  `http://IP-ESP32/capture`

  - Integrasikan dengan YOLOv8 untuk deteksi masker:  `http://IP-ESP32/relay?state=on`

## 🤖 Contoh Integrasi YOLOv8 (Python)

```
import requests
import cv2
import numpy as np
from ultralytics import YOLO

ESP32_IP = "http://192.168.0.102"
model = YOLO("mask-model.pt")

while True:
    img = requests.get(f"{ESP32_IP}/capture").content
    arr = np.frombuffer(img, np.uint8)
    frame = cv2.imdecode(arr, cv2.IMREAD_COLOR)

    result = model(frame)[0]
    labels = [model.names[c] for c in result.boxes.cls]

    if "mask" in labels:
        requests.get(f"{ESP32_IP}/relay?state=on")

    cv2.imshow("Mask Detection", frame)
    if cv2.waitKey(1) == ord("q"):
        break
```

## 🛠️ Library Arduino yang Digunakan
`esp_camera`

`WiFi`

`WebServer`

`Wire`

`Adafruit_GFX`

`Adafruit_SSD1306`

## 📄 Lisensi

Proyek ini dapat digunakan bebas untuk kebutuhan penelitian, tugas kuliah, maupun pengembangan IoT.
