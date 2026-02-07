# Sistem Monitoring dan Kontrol ESP32 Berbasis WiFi & MQTT
---

## 👨‍🎓 Identitas Mahasiswa

**Nama** : Samara Buana Tungga  
**NIM** : 23552011126  
**Kelas** : TIF K 23A  
**Mata Kuliah** : Sistem Mikroprosessor  
**Dosen Pengampu** : Muhammad Ikhwan Fathulloh 
**Universitas** : Universitas Teknologi Bandung  

---

## 📌 Deskripsi Proyek
Proyek ini merupakan implementasi sistem embedded berbasis **ESP32** yang terintegrasi dengan **WiFi dan MQTT** untuk melakukan monitoring dan kontrol perangkat secara real-time. Sistem mendukung **mode otomatis dan manual**, memanfaatkan **interupsi hardware**, **PWM**, **FreeRTOS multitasking**, serta **penyimpanan konfigurasi menggunakan Preferences (Flash Memory)**.

Sistem dikendalikan melalui **Web Dashboard** yang terhubung ke **HiveMQ Cloud** sebagai broker MQTT.

---

## 🧩 Arsitektur Sistem
Sistem terdiri dari beberapa komponen utama:
- **ESP32** sebagai perangkat utama
- **HiveMQ Cloud** sebagai MQTT Broker
- **Web Dashboard (HTML + MQTT over WebSocket)** sebagai antarmuka pengguna

Di dalam ESP32, sistem dibagi menjadi beberapa task FreeRTOS:
- WiFi Task
- MQTT Task
- Input Task (Interrupt Button)
- Output Task (LED PWM)

---

## 🔧 Fitur Utama
- Koneksi WiFi non-blocking
- Komunikasi data menggunakan MQTT Secure (TLS)
- Input tombol menggunakan **interrupt hardware**
- Kontrol LED menggunakan **PWM**
- Mode **AUTO / MANUAL**
- Penyimpanan konfigurasi menggunakan **Preferences (Flash Memory)**
- Multitasking menggunakan **FreeRTOS**
- Monitoring real-time melalui Web Dashboard

---

## 🔄 Alur Kerja Sistem
1. ESP32 terhubung ke WiFi.
2. ESP32 terkoneksi ke broker MQTT HiveMQ Cloud.
3. ESP32 mengirim status sistem (mode, uptime, PWM LED).
4. Web Dashboard menerima data dan menampilkan status.
5. User mengirim perintah melalui dashboard.
6. ESP32 menerima perintah dan mengatur LED sesuai mode.

---

## 📡 Topik MQTT
- **Publish Status:** `iot/esp32/status`
- **Subscribe Control:** `iot/esp32/control`

---

## 🖥️ Web Dashboard
Web dashboard dibuat menggunakan HTML, CSS, dan JavaScript, serta menggunakan library MQTT over WebSocket.

Fitur dashboard:
- Menampilkan status koneksi
- Menampilkan mode sistem
- Monitoring uptime
- Kontrol LED PWM (manual)
- Tombol AUTO / MANUAL

---

## 💾 Penyimpanan Data
Sistem menyimpan data berikut di Flash Memory menggunakan Preferences:
- Mode sistem (AUTO / MANUAL)
- Nilai PWM LED

Data tetap tersimpan meskipun ESP32 direstart.

---

## 📂 Struktur File
📁 ESP32-MQTT-UAS-Mikroprosessor
├── esp32/
│ └── UASMikroprosesorSamara.ino
├── web/
│ └── index.html
├── diagram/
│ └── diagram_sistem.png
└── README.md

---

## 🎥 Demo Video
[Klik di sini untuk melihat video demonstrasi](https://youtu.be/7AfgKqSewDE)

---

## 👨‍🎓 Mata Kuliah
**Sistem Mikroprosessor**  
Universitas Teknologi Bandung  
UAS Ganjil 2025/2026
