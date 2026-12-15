# Sistem Jemuran Otomatis Berbasis Arduino UNO R4 WiFi

Tugas Akhir Mikroprosesor dan Mikrokontroler (CCE61307), Program Studi Teknik Komputer.

Kanopi jemuran dibuka dan ditutup otomatis oleh servo SG90 berdasarkan **sensor hujan YL-83** dan **sensor kualitas udara MQ-135**. Keputusan memakai logika on-off dengan **histeresis** (menutup saat ADC >= 500, membuka kembali saat ADC < 450). Status ditampilkan di LCD 16x2 I2C, matriks LED 12x8 bawaan papan, dan dasbor web lokal.

**Anggota kelompok:** `[Nama 1 - NIM]`, `[Nama 2 - NIM]`, `[Nama 3 - NIM]`

## Fitur

- Mode `AUTO`: kanopi menutup jika hujan atau udara buruk, membuka kembali jika keduanya aman.
- Mode `OPEN` dan `CLOSE`: kendali manual (paksa terbuka / paksa tertutup).
- Histeresis MQ-135 (500 tutup, 450 buka) agar servo tidak bergetar di sekitar ambang.
- Pembacaan sensor periodik 250 ms memakai `millis()` (tanpa `delay()` pada jalur kendali).
- Dasbor web pada port 80 dengan polling 400 ms: digital twin kanopi, tegangan, estimasi ppm, indeks polusi, grafik tren, cermin LCD, dan log kejadian.

## Perangkat Keras

| Komponen | Fungsi |
| --- | --- |
| Arduino UNO R4 WiFi | Pengendali utama, WiFi, matriks LED |
| Sensor hujan YL-83 + modul komparator | Deteksi hujan (digital) |
| Sensor gas MQ-135 | Deteksi gas/asap (analog) |
| Servo SG90 | Penggerak kanopi |
| LCD 16x2 + ransel I2C | Tampilan status lokal |

### Konfigurasi pin

| Komponen | Pin modul | Pin Arduino | Keterangan |
| --- | --- | --- | --- |
| Sensor hujan YL-83 | DO | D7 | LOW = hujan, HIGH = kering |
| Servo SG90 | SIG | D6 | 0 derajat = terbuka, 90 derajat = tertutup |
| MQ-135 | AO | A0 | Analog 10-bit (0-1023) |
| LCD I2C | SDA / SCL | SDA / SCL (A4 / A5) | Alamat 0x27 (alternatif 0x3F) |
| Semua modul | VCC / GND | 5V / GND | GND dipakai bersama |

Catatan daya: pemanas MQ-135 dan servo SG90 menarik arus cukup besar. Jika papan reset saat servo bergerak, pisahkan suplai 5 V servo dan tetap satukan GND.

### Skema dan diagram

- Skema sambungan: [`docs/skema_rangkaian.png`](docs/skema_rangkaian.png)
- Diagram blok: [`docs/diagram_blok.png`](docs/diagram_blok.png)
- Flowchart program: [`docs/flowchart.png`](docs/flowchart.png)
- Foto prototipe: `[tambahkan foto ke docs/ lalu tautkan di sini]`

![Skema rangkaian](docs/skema_rangkaian.png)

## Platform dan Library

- Papan: **Arduino UNO R4 WiFi**
- IDE: Arduino IDE
- Paket papan: **Arduino UNO R4 Boards** (dipasang lewat Boards Manager)

| Library | Sumber |
| --- | --- |
| `WiFiS3` | Termasuk paket papan UNO R4 |
| `Servo` | Termasuk paket papan UNO R4 |
| `Wire` | Termasuk paket papan UNO R4 |
| `Arduino_LED_Matrix` | Termasuk paket papan UNO R4 |
| `LiquidCrystal_I2C` | Library Manager (cari "LiquidCrystal I2C") |
| `math.h` | Bawaan |

## Cara Kompilasi dan Menjalankan

1. Pasang Arduino IDE, lalu pasang paket **Arduino UNO R4 Boards** melalui Boards Manager.
2. Pasang library **LiquidCrystal I2C** melalui Library Manager.
3. Buka `jemuran/jemuran.ino`.
4. Ubah `ssid` dan `pass` di bagian atas kode menjadi jaringan WiFi **2,4 GHz** yang dipakai (UNO R4 WiFi tidak mendukung 5 GHz). Jangan commit kredensial asli ke repository publik.
5. Jika layar LCD kosong, ganti alamat `0x27` menjadi `0x3F`.
6. Pilih papan **Arduino UNO R4 WiFi**, hubungkan lewat USB, lalu unggah program.
7. Buka Serial Monitor pada **115200 baud**. Setelah WiFi tersambung, URL dasbor ditampilkan (juga di LCD).
8. Buka URL tersebut dari perangkat lain yang berada di jaringan yang sama.
9. Setel potensiometer pada modul sensor hujan sampai LED indikator DO padam saat pelat kering.

> MQ-135 membutuhkan waktu pemanasan awal sebelum pembacaan stabil.

## Endpoint HTTP

| Endpoint | Fungsi |
| --- | --- |
| `GET /` | Halaman dasbor |
| `GET /data` | Telemetri JSON (sensor, servo, mode, alasan, isi LCD, uptime) |
| `GET /cmd?mode=AUTO` / `OPEN` / `CLOSE` | Mengubah mode kendali |

Contoh respons `/data`:

```json
{"rain":0,"mq":185,"volt":0.90,"ppm":6.8,"pct":18,
 "airBad":0,"servo":0,"mode":"AUTO",
 "reason":"Cuaca cerah & kualitas udara nominal",
 "lcd1":"H:TDK MQ:185","lcd2":"KELUAR: AMAN    ","up":124}
```

## Struktur Repository

```
jemuran-otomatis/
├── README.md
├── jemuran/
│   └── jemuran.ino
└── docs/
    ├── skema_rangkaian.png
    ├── diagram_blok.png
    └── flowchart.png
```

## Keterbatasan yang Diketahui

- MQ-135 tidak dikalibrasi terhadap gas acuan; nilai ppm hanya estimasi. Keputusan kendali memakai nilai ADC mentah.
- Program menunggu koneksi WiFi tanpa batas waktu saat startup.
- Endpoint `/cmd` belum memiliki autentikasi.
- Mode kendali tidak disimpan dan kembali ke `AUTO` setelah papan reset.

## Hasil Pengujian

Skenario, hasil, dan analisis pengujian ada di laporan tugas akhir (Bagian 6). `[tambahkan tautan laporan atau foto/video pengujian jika diunggah ke repository]`

## Referensi

Daftar pustaka lengkap ada di laporan tugas akhir. Kurva estimasi ppm MQ-135 mengacu pada library komunitas [GeorgK/MQ135](https://github.com/GeorgK/MQ135).

