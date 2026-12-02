#pragma once
/*
 * encoder.h — Library encoder quadrature untuk ESP32 (Arduino framework)
 *
 * Fitur:
 *  - Mode X1 / X2 / X4 (resolusi 1x, 2x, 4x dari PPR)
 *  - Bisa banyak encoder sekaligus (tiap encoder punya struct sendiri)
 *  - Hitung count, RPM, dan sudut (derajat)
 *  - Arah bisa dibalik lewat software
 *
 * Catatan hardware:
 *  - Pin di-set INPUT_PULLUP (3.3V).
 *  - Pin ESP32 TIDAK tahan 5V. Kalau output encoder push-pull 5V,
 *    pakai pembagi tegangan / level shifter.
 */

#include <Arduino.h>

typedef enum {
  ENC_X1 = 1,   // hitung naik di channel A saja
  ENC_X2 = 2,   // hitung naik + turun di channel A
  ENC_X4 = 4    // hitung semua tepi di A dan B (resolusi tertinggi)
} encoder_mode_t;

typedef struct {
  // konfigurasi
  uint8_t        pinA;
  uint8_t        pinB;
  encoder_mode_t mode;
  float          countsPerRev;   // PPR * mode * gear
  int8_t         dir;            // +1 normal, -1 terbalik
  uint16_t       sampleMs;       // interval hitung RPM

  // data dari ISR
  volatile int32_t count;
  volatile uint8_t prevState;

  // data hitung RPM
  int32_t  lastCount;
  uint32_t lastTime;
  float    rpm;
} encoder_t;

/*
 * Inisialisasi encoder.
 *  pinA, pinB : pin channel A dan B
 *  ppr        : pulsa per putaran satu channel (lihat datasheet)
 *  gear       : rasio gearbox (1.0 kalau mau RPM motor, mis. 30.0 untuk 1:30)
 *  mode       : ENC_X1 / ENC_X2 / ENC_X4
 *  sampleMs   : interval hitung RPM dalam ms (mis. 100)
 */
void    encoder_init(encoder_t *enc, uint8_t pinA, uint8_t pinB,
                     uint16_t ppr, float gear,
                     encoder_mode_t mode, uint16_t sampleMs);

// Panggil di loop(). Return true kalau nilai RPM baru saja diperbarui.
bool    encoder_update(encoder_t *enc);

int32_t encoder_get_count(encoder_t *enc);      // jumlah count (bertanda)
float   encoder_get_rpm(encoder_t *enc);        // RPM terakhir (bertanda: + maju, - mundur)
float   encoder_get_revolutions(encoder_t *enc);// total putaran (bisa pecahan)
float   encoder_get_angle_deg(encoder_t *enc);  // sudut 0..360 derajat

void    encoder_reset(encoder_t *enc);          // nolkan count
void    encoder_set_reverse(encoder_t *enc, bool reverse); // balik arah
void    encoder_end(encoder_t *enc);            // lepas interrupt