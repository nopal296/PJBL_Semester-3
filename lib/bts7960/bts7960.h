#ifndef BTS7960_H
#define BTS7960_H

/*
 * Library C untuk driver motor BTS7960 di ESP32 (ESP-IDF).
 * Versi 3 pin: RPWM, LPWM, dan satu pin EN. Tanpa pembacaan arus (pin IS).
 *
 * Wiring: pin R_EN dan L_EN pada modul disambung jadi satu, lalu ke satu GPIO (EN).
 *
 * Resolusi PWM bisa diatur (8..16 bit). Rentang kecepatan mengikuti resolusi:
 *   speed 0 .. max_speed, dengan max_speed = 2^res_bits - 1
 *   (8 bit = 255, 10 bit = 1023, 11 bit = 2047, 12 bit = 4095)
 *
 *   bts7960_init(&m, rpwm, lpwm, en, freq, res_bits)   setting pin + PWM, sekali
 *   bts7960_kanan(&m, speed)        putar kanan, speed 0..max_speed
 *   bts7960_kiri(&m, speed)         putar kiri,  speed 0..max_speed
 *   bts7960_set_speed(&m, speed)    -max_speed..+max_speed
 *   bts7960_set_percent(&m, pct)    -100.0..+100.0 (tidak tergantung resolusi)
 *   bts7960_stop(&m)                bebas berputar (coast)
 *   bts7960_brake(&m)               rem
 *
 * Syarat frekuensi: freq_hz * 2^res_bits <= 80.000.000
 *   11 bit -> freq maks 39.062 Hz    12 bit -> 19.531 Hz
 *   13 bit ->  9.765 Hz              14 bit ->  4.882 Hz
 */

#include <stdint.h>
#include "esp_err.h"
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    gpio_num_t rpwm;         /* PWM arah kanan */
    gpio_num_t lpwm;         /* PWM arah kiri */
    gpio_num_t en;           /* enable bersama (R_EN + L_EN) */
    uint8_t    res_bits;     /* resolusi PWM (bit) */
    uint32_t   max_speed;    /* 2^res_bits - 1, nilai speed maksimum */
    int        speed;        /* kecepatan terakhir, -max_speed..+max_speed */
} bts7960_t;

/* Pin ditulis angka GPIO biasa (25, 26, ...), aman dari C maupun C++.
 * freq_hz : frekuensi PWM (disarankan 10000..20000)
 * res_bits: resolusi PWM, 8..16 (contoh 11 untuk 2048 langkah)
 * Ketiga pin harus berbeda. Driver mati (EN = LOW) setelah init. */
esp_err_t bts7960_init(bts7960_t *m, int rpwm, int lpwm, int en,
                       uint32_t freq_hz, uint8_t res_bits);

void bts7960_kanan(bts7960_t *m, uint32_t speed);
void bts7960_kiri(bts7960_t *m, uint32_t speed);
void bts7960_set_speed(bts7960_t *m, int speed);
void bts7960_set_percent(bts7960_t *m, float percent);
void bts7960_stop(bts7960_t *m);
void bts7960_brake(bts7960_t *m);

#ifdef __cplusplus
}
#endif

#endif /* BTS7960_H */