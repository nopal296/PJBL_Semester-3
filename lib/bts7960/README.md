# Library BTS7960 untuk ESP32 (C, ESP-IDF)

Library C sederhana untuk mengontrol motor DC dengan modul driver **BTS7960 (H-bridge)** menggunakan **ESP32 WROOM-32**. Fitur utama: putar **kanan**, putar **kiri**, atur **kecepatan**, **stop** (bebas berputar), dan **rem**.

PWM disetel **sekali** di `bts7960_init()` (satu timer LEDC dipakai dua channel), setelah itu cukup memanggil fungsi kecepatan.

> **Status:** sintaks C dan C++ sudah dicek dengan compiler, tetapi library ini belum diuji pada semua versi ESP-IDF maupun semua modul BTS7960. Uji dulu motor tanpa beban dan catu daya kecil sebelum dipakai pada beban sebenarnya.

---

## Daftar Isi

1. [Fitur dan Batasan](#1-fitur-dan-batasan)
2. [Kebutuhan](#2-kebutuhan)
3. [Struktur Proyek](#3-struktur-proyek)
4. [Wiring dan Pin](#4-wiring-dan-pin)
5. [Instalasi dan Build](#5-instalasi-dan-build)
6. [Konfigurasi](#6-konfigurasi)
7. [Referensi API](#7-referensi-api)
8. [Contoh Pemakaian](#8-contoh-pemakaian)
9. [Cara Kerja BTS7960](#9-cara-kerja-bts7960)
10. [Perhitungan](#10-perhitungan)
11. [Troubleshooting](#11-troubleshooting)
12. [Keselamatan](#12-keselamatan)

---

## 1. Fitur dan Batasan

**Fitur**

- Kecepatan 0 sampai `max_speed` untuk tiap arah, atau bertanda lewat `bts7960_set_speed()`. Rentangnya mengikuti resolusi PWM (255 untuk 8 bit, 2047 untuk 11 bit), atau pakai persen lewat `bts7960_set_percent()`.
- PWM hardware (LEDC), **frekuensi dan resolusi dapat diatur** (8 sampai 16 bit, contoh 20 kHz dengan 11 bit).
- Pin enable (R_EN, L_EN) diaktifkan otomatis saat motor dijalankan.
- Dead time otomatis saat membalik arah langsung, supaya tidak terjadi hubung singkat antar half-bridge.
- Dapat dipanggil dari C maupun C++ (header memakai `extern "C"`).

**Batasan**

| Hal | Keterangan |
|---|---|
| Jumlah motor | **Satu motor** per proyek. Timer dan channel LEDC dikunci (timer 0, channel 0 dan 1) |
| Resolusi PWM | Frekuensi dan resolusi saling membatasi (lihat 10.3) |
| Ramp (naik bertahap) | Tidak ada. Lihat contoh soft start manual di bagian 8 |
| Pembacaan arus (pin IS) | Tidak diimplementasikan. Rumus hitungnya ada di bagian 10.6 |
| Proteksi over-current | Tidak ada |
| Thread safety | Tidak aman dipanggil dari beberapa task sekaligus tanpa mutex |

---

## 2. Kebutuhan

| Kebutuhan | Keterangan |
|---|---|
| Board | ESP32 WROOM-32 (ESP32 DevKit) |
| Driver motor | Modul BTS7960 (43 A, H-bridge) |
| Framework | ESP-IDF 5.x (platform `espressif32` PlatformIO versi 6.x memakai ESP-IDF 5.x) |
| Alat build | PlatformIO (VS Code) atau `idf.py` |
| Driver USB | CP210x atau CH340, sesuai chip di board |

---

## 3. Struktur Proyek

```
BTS7960_C_PIO/
├── platformio.ini        <- framework = espidf
├── CMakeLists.txt        <- CMake proyek (standar ESP-IDF)
├── README.md
└── src/
    ├── CMakeLists.txt    <- daftar file sumber
    ├── main.c            <- program utama (contoh)
    ├── bts7960.h         <- header library
    └── bts7960.c         <- implementasi library
```

Untuk memakai library di proyek lain, salin `bts7960.h` dan `bts7960.c` ke folder `src/` proyek itu, lalu tambahkan `"bts7960.c"` ke daftar `SRCS` di `src/CMakeLists.txt`.

---

## 4. Wiring dan Pin

### 4.1 Pin ESP32 ke modul BTS7960

| GPIO ESP32 | Pin BTS7960 | Fungsi |
|---|---|---|
| 25 | RPWM | PWM arah kanan |
| 26 | LPWM | PWM arah kiri |
| 27 | R_EN | Enable sisi kanan |
| 13 | L_EN | Enable sisi kiri |
| 3V3 atau 5V | VCC | Catu logika modul (cek modul Anda) |
| GND | GND | Ground logika (**wajib tersambung**) |
| - | R_IS, L_IS | Sensor arus, tidak dipakai library (boleh dikosongkan) |

Pin dapat diganti saat memanggil `bts7960_init()`. Pin yang sebaiknya dihindari: GPIO 0, 1, 2, 3, 5, 6-11, 12, 15 (strapping, UART, flash). GPIO 34-39 hanya input sehingga tidak bisa dipakai untuk pin keluaran.

### 4.2 Sisi daya modul

| Terminal modul | Disambungkan ke |
|---|---|
| B+ | Positif catu motor |
| B- | Negatif catu motor |
| M+ dan M- | Kedua kabel motor DC |

```
Catu motor (+) ──────────── B+ ┐
Catu motor (−) ──────────── B− │  BTS7960   ┌── M+ ── Motor
                               ├────────────┤
ESP32 GND ───────────────── GND│            └── M− ── Motor
ESP32 GPIO25 ────────────── RPWM
ESP32 GPIO26 ────────────── LPWM
ESP32 GPIO27 ────────────── R_EN
ESP32 GPIO13 ────────────── L_EN
ESP32 3V3/5V ────────────── VCC
```

Catatan wiring:

- GND ESP32, GND logika modul, dan negatif catu motor harus **bersama**.
- Catu motor **terpisah** dari catu ESP32 (jangan memberi daya motor dari pin 3V3/5V ESP32).
- Pasang kapasitor elektrolit (misalnya 1000 µF atau lebih) dekat terminal B+ dan B- untuk meredam lonjakan.
- Sinyal 3,3 V dari ESP32 umumnya terbaca sebagai HIGH oleh input modul, tetapi ambang batas bergantung pada modulnya. Jika motor tidak merespons, coba catu VCC logika modul dengan 5 V.

---

## 5. Instalasi dan Build

### 5.1 PlatformIO (VS Code)

1. Pasang VS Code dan ekstensi **PlatformIO IDE**.
2. Pasang driver USB (CP210x atau CH340).
3. Buka folder proyek ini di VS Code.
4. Pastikan `platformio.ini` berisi:

   ```ini
   [env:esp32dev]
   platform = espressif32
   board = esp32dev
   framework = espidf
   monitor_speed = 115200
   ```

   `framework` **harus `espidf`**. Jika `arduino`, file `main.c` tidak akan dipakai.
5. Klik ikon centang (Build), lalu panah (Upload), lalu ikon colok (Monitor). Atau dari terminal:

   ```
   pio run                  # build
   pio run -t upload        # upload
   pio device monitor       # serial monitor
   ```

Build pertama lama karena PlatformIO mengunduh ESP-IDF dan toolchain (sekitar 1 GB, perlu internet).

### 5.2 idf.py (tanpa PlatformIO)

Ganti nama folder `src` menjadi `main`, lalu:

```
idf.py set-target esp32
idf.py build flash monitor
```

---

## 6. Konfigurasi

### 6.1 Parameter `bts7960_init()`

```c
bts7960_init(&motor, rpwm, lpwm, ren, len, freq_hz, res_bits);
```

| Parameter | Arti | Contoh | Catatan |
|---|---|---|---|
| `rpwm` | GPIO pin RPWM | 25 | Pin keluaran |
| `lpwm` | GPIO pin LPWM | 26 | Pin keluaran |
| `ren` | GPIO pin R_EN | 27 | Pin keluaran |
| `len` | GPIO pin L_EN | 13 | Pin keluaran |
| `freq_hz` | Frekuensi PWM (Hz) | 20000 | Disarankan 10000 sampai 20000 |
| `res_bits` | Resolusi PWM (bit) | 11 | 8 sampai 16. Menentukan `max_speed` = 2^bit - 1 |

`bts7960_init()` mengembalikan `ESP_OK` jika berhasil. Hasilnya `ESP_ERR_INVALID_ARG` jika `freq_hz` = 0, `res_bits` di luar 8..16, atau kombinasi frekuensi dan resolusi tidak mungkin (lihat 6.2).

### 6.2 Memilih frekuensi dan resolusi

Keduanya berebut clock 80 MHz, sehingga harus memenuhi:

```
freq_hz × 2^res_bits ≤ 80.000.000
```

| Resolusi | Jumlah langkah | `max_speed` | Frekuensi maksimum | Contoh kombinasi aman |
|---|---|---|---|---|
| 8 bit | 256 | 255 | 312.500 Hz | 20 kHz |
| 10 bit | 1.024 | 1.023 | 78.125 Hz | 20 kHz |
| **11 bit** | 2.048 | 2.047 | **39.062 Hz** | **20 kHz** |
| 12 bit | 4.096 | 4.095 | 19.531 Hz | 15 kHz (tidak muat pada 20 kHz) |
| 13 bit | 8.192 | 8.191 | 9.765 Hz | 9 kHz |
| 14 bit | 16.384 | 16.383 | 4.882 Hz | 4,5 kHz (motor mungkin berdengung) |

Kesimpulan: **11 bit pada 20 kHz** adalah pilihan terbaik. Untuk 12 bit atau lebih, frekuensi harus diturunkan, dan di bawah sekitar 5 kHz motor cenderung berdengung. Resolusi di atas 11 bit jarang terasa pada kontrol motor DC.

Contoh pengaturan:

```c
bts7960_init(&motor, 25, 26, 27, 13, 20000, 11);   // 11 bit, speed 0..2047
bts7960_init(&motor, 25, 26, 27, 13, 15000, 12);   // 12 bit, speed 0..4095
bts7960_init(&motor, 25, 26, 27, 13, 20000,  8);   // 8 bit,  speed 0..255
```

### 6.3 Konstanta di `bts7960.c`

| Konstanta | Nilai | Fungsi |
|---|---|---|
| `PWM_TIMER` | `LEDC_TIMER_0` | Timer LEDC yang dipakai |
| `PWM_CH_R` / `PWM_CH_L` | channel 0 / 1 | Channel LEDC untuk RPWM / LPWM |
| `PWM_MODE` | `LEDC_LOW_SPEED_MODE` | Mode kecepatan LEDC |
| `RES_BITS_MIN` / `RES_BITS_MAX` | 8 / 16 | Batas resolusi yang diterima |
| `DEAD_TIME_US` | 100 | Jeda (µs) saat membalik arah langsung |
| `APB_CLK_HZ` | 80000000 | Clock APB ESP32, dipakai untuk validasi |

---

## 7. Referensi API

Header: `#include "bts7960.h"`

### Tipe data

```c
typedef struct {
    gpio_num_t rpwm, lpwm, ren, len;   // pin
    uint8_t    res_bits;               // resolusi PWM
    uint32_t   max_speed;              // 2^res_bits - 1
    int        speed;                  // kecepatan terakhir, -max_speed..+max_speed
} bts7960_t;
```

Field `speed` bisa dibaca langsung: positif berarti sedang ke kanan, negatif ke kiri, 0 berarti diam. Field `max_speed` berguna agar kode tidak bergantung pada angka resolusi.

### Fungsi

| Fungsi | Keterangan |
|---|---|
| `esp_err_t bts7960_init(bts7960_t *m, int rpwm, int lpwm, int ren, int len, uint32_t freq_hz, uint8_t res_bits)` | Menyetel pin dan PWM. Panggil **sekali** sebelum fungsi lain. Driver mati (EN = LOW) setelah init |
| `void bts7960_kanan(bts7960_t *m, uint32_t speed)` | Putar kanan, `speed` 0..`max_speed`. Mengaktifkan EN otomatis |
| `void bts7960_kiri(bts7960_t *m, uint32_t speed)` | Putar kiri, `speed` 0..`max_speed`. Mengaktifkan EN otomatis |
| `void bts7960_set_speed(bts7960_t *m, int speed)` | -`max_speed`..+`max_speed`. Positif = kanan, negatif = kiri, 0 = `stop()`. Nilai berlebih dipotong |
| `void bts7960_set_percent(bts7960_t *m, float percent)` | -100.0..+100.0 persen, tidak bergantung resolusi. Positif = kanan, negatif = kiri |
| `void bts7960_stop(bts7960_t *m)` | PWM 0 dan EN LOW. Motor **bebas berputar** (coast) |
| `void bts7960_brake(bts7960_t *m)` | PWM 0 dan EN tetap HIGH. Motor **direm** |

### Perilaku penting

- **Nilai `speed` langsung menjadi nilai duty PWM.** Pada 11 bit, `speed` 1024 kira-kira 50 %, dan 2047 adalah 100 %.
- Jika Anda mengubah `res_bits`, **angka `speed` lama ikut berubah artinya**. Contoh: `kanan(&m, 150)` setara 59 % pada 8 bit tetapi hanya sekitar 7 % pada 11 bit. Gunakan `bts7960_set_percent()` supaya kode tidak terpengaruh resolusi.
- Setelah `init`, motor tidak bergerak sampai Anda memanggil `kanan`, `kiri`, `set_speed`, atau `set_percent`.
- `kanan(0)` atau `kiri(0)` membuat PWM 0 dengan EN tetap HIGH, yaitu kondisi **rem**. Untuk berhenti bebas, pakai `bts7960_stop()` atau `set_speed(0)`.
- Saat membalik arah langsung, library mematikan sisi lama, menunggu 100 µs, lalu menyalakan sisi baru.

---

## 8. Contoh Pemakaian

### 8.1 Dasar (C), 11 bit

```c
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "bts7960.h"

void app_main(void)
{
    bts7960_t motor;

    // RPWM=25, LPWM=26, R_EN=27, L_EN=13, PWM 20 kHz, resolusi 11 bit
    if (bts7960_init(&motor, 25, 26, 27, 13, 20000, 11) != ESP_OK) {
        printf("BTS7960 gagal init\n");
        return;
    }

    bts7960_set_percent(&motor, 60);       // kanan 60 %
    vTaskDelay(pdMS_TO_TICKS(3000));

    bts7960_stop(&motor);                  // berhenti bebas
    vTaskDelay(pdMS_TO_TICKS(1500));

    bts7960_kiri(&motor, 1000);            // kiri, nilai langsung (0..2047)
    vTaskDelay(pdMS_TO_TICKS(3000));

    bts7960_brake(&motor);                 // rem
}
```

### 8.2 Memakai `set_speed` dan `set_percent`

```c
bts7960_set_speed(&motor,  1500);   // kanan 1500 dari 2047 (11 bit)
bts7960_set_speed(&motor, -800);    // kiri 800
bts7960_set_speed(&motor,  0);      // stop (coast)

bts7960_set_percent(&motor,  75.0f);   // kanan 75 %
bts7960_set_percent(&motor, -30.5f);   // kiri 30,5 %
```

### 8.3 Soft start manual

Library tidak punya ramp bawaan. Naikkan kecepatan bertahap di kode, dengan langkah dalam persen supaya tidak tergantung resolusi:

```c
for (int p = 0; p <= 80; p += 2) {
    bts7960_set_percent(&motor, p);
    vTaskDelay(pdMS_TO_TICKS(50));     // 41 langkah x 50 ms ≈ 2 detik
}
```

### 8.4 Mengganti resolusi

Cukup ubah argumen terakhir `init`, dan pastikan frekuensi masih memenuhi syarat di 6.2:

```c
bts7960_init(&motor, 25, 26, 27, 13, 15000, 12);   // 12 bit, 15 kHz
printf("speed maks = %lu\n", (unsigned long)motor.max_speed);   // 4095
```

### 8.5 Dipanggil dari C++ (`main.cpp`)

```cpp
#include "bts7960.h"

extern "C" void app_main(void)
{
    bts7960_t motor;
    bts7960_init(&motor, 25, 26, 27, 13, 20000, 11);   // angka GPIO biasa boleh
    bts7960_set_percent(&motor, 60);
}
```

Pada C++, `app_main` harus dideklarasikan `extern "C"`.

---

## 9. Cara Kerja BTS7960

Modul BTS7960 berisi dua half-bridge (kanan dan kiri). Tiap sisi punya satu pin PWM dan satu pin enable.

| R_EN, L_EN | RPWM | LPWM | Hasil pada motor | Fungsi library |
|---|---|---|---|---|
| 1 | PWM | 0 | Berputar **kanan** | `bts7960_kanan` |
| 1 | 0 | PWM | Berputar **kiri** | `bts7960_kiri` |
| 1 | 0 | 0 | **Rem** (kedua low-side aktif) | `bts7960_brake` |
| 0 | - | - | **Bebas berputar** (output mengambang) | `bts7960_stop` |
| 1 | PWM | PWM | **Terlarang**, bisa menimbulkan arus besar | Tidak pernah dilakukan library |

Satu sinyal PWM tidak cukup untuk dua arah, karena itu BTS7960 memakai dua pin PWM. Dua channel LEDC library ini berbagi **satu timer**, sehingga frekuensinya sama.

---

## 10. Perhitungan

### 10.1 Rumus frekuensi PWM (LEDC ESP32)

```
f_pwm = f_clk / (divider × 2^resolusi)
```

| Simbol | Nilai |
|---|---|
| `f_clk` | 80 MHz (clock APB; pada frekuensi ini pemilihan clock otomatis memakai APB) |
| `divider` | Pembagi clock, bagian pecahannya 8 bit (kelipatan 1/256), minimal 1 |
| `resolusi` | `res_bits`, jumlah langkah = 2^resolusi |

Dibalik, untuk mencari pembagi dari frekuensi dan resolusi yang dipilih:

```
divider = f_clk / (f_pwm × 2^resolusi)
```

### 10.2 Contoh: 20 kHz, 11 bit

```
divider = 80.000.000 / (20.000 × 2048) = 1,953125
```

Karena 1,953125 = 1 + 244/256, pembagi ini tepat, sehingga frekuensi aktual **tepat 20.000 Hz**.

| Besaran | Perhitungan | Hasil |
|---|---|---|
| Periode PWM | 1 / 20.000 Hz | 50 µs |
| Lebar satu langkah duty | 50 µs / 2048 | ±24,4 ns |
| `max_speed` | 2^11 − 1 | 2047 |
| Ketelitian kecepatan | 100 % / 2047 | ±0,049 % per langkah |

Perbandingan ketelitian per langkah: 8 bit = 0,392 %, 10 bit = 0,098 %, 11 bit = 0,049 %.

### 10.3 Batas frekuensi menurut resolusi

Pembagi minimal 1, maka:

```
f_pwm maksimum = f_clk / 2^resolusi
resolusi maksimum = floor( log2( f_clk / f_pwm ) )
```

| Resolusi | f maksimum (Hz) | Pembagi pada contoh | Contoh f | f aktual | Galat |
|---|---|---|---|---|---|
| 10 bit | 78.125 | 3,90625 | 20 kHz | 20.000 Hz | 0 % |
| 11 bit | 39.062 | 1,953125 | 20 kHz | 20.000 Hz | 0 % |
| 12 bit | 19.531 | 1,30078 | 15 kHz | ≈ 15.015 Hz | +0,1 % |
| 12 bit | 19.531 | 1,02734 | 19 kHz | ≈ 19.011 Hz | +0,06 % |
| 13 bit | 9.765 | 1,0859 | 9 kHz | ≈ 8.993 Hz | −0,08 % |

Contoh 12 bit pada 20 kHz **gagal**: 20.000 × 4096 = 81,92 juta, lebih besar dari 80 juta, sehingga `bts7960_init()` mengembalikan `ESP_ERR_INVALID_ARG`.

Resolusi tertinggi untuk frekuensi umum:

| Frekuensi | f_clk / f_pwm | Resolusi maksimum |
|---|---|---|
| 5 kHz | 16.000 | 13 bit |
| 10 kHz | 8.000 | 12 bit |
| 15 kHz | 5.333 | 12 bit |
| 20 kHz | 4.000 | 11 bit |
| 25 kHz | 3.200 | 11 bit |
| 40 kHz | 2.000 | 10 bit |

BTS7960 sendiri dibatasi sekitar 25 kHz pada datasheet, jadi frekuensi praktis jauh di bawah batas LEDC.

### 10.4 Memilih frekuensi

| Frekuensi | Dampak |
|---|---|
| Di bawah 5 kHz | Motor sering berdengung terdengar |
| 10 sampai 20 kHz | Aman dan tidak terdengar, **disarankan** |
| Mendekati 25 kHz | Batas atas BTS7960, rugi switching naik |
| Di atas 25 kHz | Tidak disarankan untuk BTS7960 |

### 10.5 Konversi `speed` ke duty

Nilai `speed` **sama dengan nilai duty LEDC**, sehingga:

```
duty (%) = speed / max_speed × 100
speed    = persen / 100 × max_speed
```

Contoh pada 11 bit (`max_speed` = 2047), hasil `bts7960_set_percent()` dengan pembulatan:

| Persen | `speed` |
|---|---|
| 0 % | 0 |
| 10 % | 205 |
| 25 % | 512 |
| 50 % | 1024 |
| 75 % | 1535 |
| 100 % | 2047 |

Pada 12 bit (`max_speed` = 4095): 25 % = 1024, 50 % = 2048, 100 % = 4095.

Angka 2047 menghasilkan duty sekitar 99,95 %, bukan 100 % mutlak, karena nilai tertinggi yang dipakai library adalah 2^bit − 1. Selisihnya tidak berarti untuk kontrol motor.

### 10.6 Tegangan rata-rata ke motor

```
V_rata-rata ≈ (persen / 100) × V_catu
```

| Persen | Catu 12 V | Catu 24 V |
|---|---|---|
| 25 % | 3,0 V | 6,0 V |
| 50 % | 6,0 V | 12,0 V |
| 75 % | 9,0 V | 18,0 V |
| 100 % | 12,0 V | 24,0 V |

Ini perkiraan ideal. Tegangan sebenarnya sedikit lebih rendah karena jatuh tegangan di BTS7960. Pada kecepatan rendah, motor mungkin tidak mulai berputar karena friksi, jadi ada batas minimum yang perlu Anda cari lewat percobaan.

### 10.7 Dead time

`DEAD_TIME_US` = 100 µs, yaitu **2 periode PWM** pada 20 kHz (2 × 50 µs). Jeda ini cukup agar sisi lama padam sebelum sisi baru menyala. Pada frekuensi lebih rendah, nilai ini tetap aman.

### 10.8 Membaca arus lewat pin IS (opsional, tidak ada di library)

Jika Anda ingin membaca arus sendiri dengan ADC1 (pin IS ke GPIO 32 atau 33), rumusnya:

```
I_beban = (V_IS / R_IS) × 8500
```

`8500` adalah rasio arus tipikal BTS7960 (k_ILIS), dan `R_IS` adalah resistor dari pin IS ke GND (umumnya 1 kΩ pada modul). Dengan R_IS = 1 kΩ:

| Besaran | Perhitungan | Hasil |
|---|---|---|
| Tegangan per ampere | 1000 / 8500 | ≈ 0,118 V per A |
| Arus saat V_IS = 3,3 V | 3,3 / 1000 × 8500 | ≈ 28 A |

Pin ADC ESP32 maksimum 3,3 V, jadi arus lebih dari sekitar 28 A akan melebihi batas. Gunakan pembagi tegangan atau resistor R_IS lebih kecil bila perlu. Nilai 8500 punya toleransi cukup besar, jadi kalibrasi dengan amperemeter.

---

## 11. Troubleshooting

| Gejala | Kemungkinan penyebab dan solusi |
|---|---|
| Error `invalid conversion from 'int' to 'gpio_num_t'` | Terjadi bila library lama dipanggil dari C++. Gunakan versi terbaru `bts7960.h/.c` (pin sudah berupa `int`), atau tulis `GPIO_NUM_25` dan seterusnya |
| Error `too few arguments to function 'bts7960_init'` | Versi terbaru butuh argumen terakhir `res_bits`. Tambahkan, misalnya `, 11` |
| Error `undefined reference to bts7960_init` | Header tidak memakai `extern "C"`. Gunakan versi terbaru header |
| `main.c` tidak terpakai atau tidak ada `app_main` | `framework` di `platformio.ini` masih `arduino`. Ganti ke `espidf` |
| Port COM tidak muncul | Pasang driver CP210x atau CH340, ganti kabel USB (pastikan kabel data) |
| Upload macet di "Connecting..." | Tahan tombol **BOOT** saat upload dimulai |
| Motor tidak bergerak sama sekali | Cek GND bersama, catu motor (B+/B−), VCC logika modul, dan pin R_EN/L_EN. Coba catu VCC logika dengan 5 V |
| Motor hanya berputar ke satu arah | Cek kabel RPWM dan LPWM, dan pastikan kedua pin EN tersambung |
| Arah terbalik dari yang diinginkan | Tukar pin RPWM dan LPWM di `bts7960_init()`, atau tukar kabel motor |
| Motor berdengung | Naikkan frekuensi (10 sampai 20 kHz) atau naikkan kecepatan minimum. Resolusi tinggi menuntut frekuensi rendah, jadi pilih 11 bit pada 20 kHz |
| Kecepatan terasa jauh lebih lambat setelah resolusi dinaikkan | Angka `speed` ikut skala resolusi. Ganti dengan `bts7960_set_percent()` atau kalikan dengan `max_speed` |
| Motor tersentak saat start | Naikkan kecepatan bertahap (lihat contoh soft start di 8.3) |
| `bts7960_init` mengembalikan `ESP_ERR_INVALID_ARG` | `freq_hz` = 0, `res_bits` di luar 8..16, atau `freq_hz × 2^res_bits` melebihi 80 juta (lihat 6.2). Contoh: 12 bit pada 20 kHz tidak muat |
| ESP32 reset saat motor menyala | Catu motor dan ESP32 berbagi catu yang lemah. Pisahkan catu atau tambah kapasitor |

---

## 12. Keselamatan

- Uji pertama kali dengan **catu daya rendah** dan motor **tanpa beban**.
- Jangan memberi tegangan motor melebihi rating modul BTS7960 Anda dan rating motor.
- BTS7960 bisa panas pada arus besar. Pasang heatsink dan beri sirkulasi udara.
- Sediakan **saklar darurat** atau pemutus catu motor yang terpisah dari ESP32.
- Hindari membalik arah mendadak dari kecepatan penuh pada motor besar. Turunkan kecepatan atau panggil `bts7960_stop()` dulu.
- Pastikan GND bersama dan sambungan B+/B− kuat. Sambungan longgar pada arus besar bisa memicu panas dan percikan.
