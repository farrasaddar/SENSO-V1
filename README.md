# SENSO — Smart Environmental and Sensor Object (v1)

**SENSO** adalah perangkat pendamping interaktif berbasis **ESP32** yang menggabungkan pemantauan kondisi lingkungan secara *real-time* dengan animasi ekspresi wajah pada layar OLED serta respons audio melalui *buzzer*. Proyek ini dikembangkan secara mandiri untuk kebutuhan *expo* sekolah dan menggunakan arsitektur pemrograman *non-blocking* (`millis()`) agar animasi dan pembacaan sensor tetap berjalan responsif[cite: 1, 2, 3].

> **Catatan Status Proyek:** Proyek ini merupakan versi v1 yang telah digunakan pada ajang *expo* sekolah (SMAN 4 Banda Aceh) dan diarsipkan untuk dokumentasi portofolio. Rangkaian fisik perangkatnya sudah dibongkar setelah pameran selesai.

---

## Fitur Utama

* **Ekspresi Wajah Interaktif (RoboEyes + OLED 128×64):** Menampilkan berbagai ekspresi seperti *default*, *happy*, *angry*, *sleepy*, *asleep* (lengkap dengan animasi `Zz..`), *scared*, *wink*, serta gerakan melirik (`lookAround`)[cite: 2, 3].
* **Reaksi Otomatis dari Sensor:**
  * **Sensor Cahaya (Analog):** Memicu mode *sleepy* saat cahaya redup (`< 800`) dan *asleep* saat gelap (`< 300`), selama fitur *auto-sleep* sensor cahaya aktif.
  * **Sensor Jarak Ultrasonik (HC-SR04):** Memicu ekspresi *scared* ketika mendeteksi objek sangat dekat (`< 10 cm`)[cite: 2].
* **Pemantauan Lingkungan Non-Blocking:** Membaca suhu & kelembaban (DHT11), intensitas cahaya, dan jarak objek tanpa menghambat *loop* utama[cite: 2].
* **Kontrol 4 Tombol & Kombinasi Tombol (*Combo Key*):** Mendukung perpindahan mode tampilan cepat serta pengaturan volume *buzzer* dan *auto-sleep*[cite: 2].

---

## Perangkat Keras & Pinout (ESP-WROVER-KIT)

| Komponen | Pin / Koneksi | Keterangan |
| :--- | :--- | :--- |
| **Mikrokontroler** | ESP32 (`esp-wrover-kit`) | Framework Arduino via PlatformIO (`115200` baud)[cite: 1, 2] |
| **Layar OLED SSD1306 (128×64)** | `SDA`: GPIO 21, `SCL`: GPIO 22 | I2C (`0x3C`) untuk wajah & menu info[cite: 2] |
| **Buzzer** | GPIO 25 | Efek suara ekspresi dengan 4 level volume (`0`–`3`)[cite: 2, 3] |
| **DHT11** | GPIO 4 | Pembacaan suhu (°C) dan kelembaban (%)[cite: 2] |
| **Sensor Cahaya** | GPIO 34 (ADC) | Pembacaan nilai *raw* intensitas cahaya[cite: 2] |
| **HC-SR04** | `TRIG`: GPIO 12, `ECHO`: GPIO 14 | Pengukuran jarak objek (cm)[cite: 2] |
| **Tombol Kuning** | GPIO 18 (`INPUT_PULLUP`) | *Random mood* (lepas) atau tombol *hold* untuk *combo*[cite: 2] |
| **Tombol Biru** | GPIO 19 (`INPUT_PULLUP`) | Mode tampilan Suhu & Kelembaban[cite: 2] |
| **Tombol Merah** | GPIO 23 (`INPUT_PULLUP`) | Mode tampilan Sensor Cahaya[cite: 2] |
| **Tombol Hijau** | GPIO 5 (`INPUT_PULLUP`) | Mode tampilan Jarak Objek (atau ganti halaman *About*)[cite: 2] |

---

## Panduan Penggunaan Tombol

### Penekanan Normal
* **Tombol Biru:** Menampilkan data **Suhu (°C)** dan **Kelembaban (%)**[cite: 2].
* **Tombol Merah:** Menampilkan nilai *raw* **Sensor Cahaya** dan status terang/redup[cite: 2].
* **Tombol Hijau:** Menampilkan **Jarak Objek (cm)** (atau berpindah halaman `1/2` dan `2/2` saat berada di menu *About*)[cite: 2].
* **Tombol Kuning (tekan & lepas tanpa *combo*):** Kembali ke mode animasi wajah dan memicu *random mood* jika kondisi sensor normal[cite: 2].

### Kombinasi Tombol (Tahan Tombol Kuning + Tekan Tombol Lain)
* **Kuning + Biru:** Mengatur level volume *buzzer* (`0` = Mute, `1` = Low, `2` = Mid, `3` = High)[cite: 2, 3].
* **Kuning + Merah:** Menyalakan/mematikan fitur *auto-sleep* berbasis sensor cahaya (`SENSOR SLEEP: ON/OFF`)[cite: 2].
* **Kuning + Hijau:** Membuka halaman informasi proyek & pengembang (*About*)[cite: 2].

---

## Struktur Proyek

```text
SENSO-V1/
├── include/
│   └── RoboEyesManager.h   # Kelas pembungkus animasi RoboEyes dan nada buzzer
├── src/
│   └── main.cpp            # Logika utama, pembacaan sensor non-blocking, tombol, & render OLED
├── lib/                    # Library lokal proyek (jika ada)
├── test/                   # Folder pengujian PlatformIO
├── .gitignore              # Mengabaikan .pio, .vscode, dan file sementara
└── platformio.ini          # Konfigurasi board ESP32 dan dependensi library