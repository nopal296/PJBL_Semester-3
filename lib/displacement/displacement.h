#ifndef DISPLACEMENT_H
#define DISPLACEMENT_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Potensiometer / Angular Displacement Sensor WDD35D4-5K
typedef struct {
  // --- konfigurasi ---
  uint8_t  pin;          // pakai ADC1 (GPIO32-39)
  uint8_t  samples;      // jumlah sampel oversampling
  float    range_deg;    // sudut efektif elektrik
  float    mv_min;       // mV di ujung minimum
  float    mv_max;       // mV di ujung maksimum
  float    zero_deg;     // offset nol (derajat)
  float    alpha;        // filter EMA (0..1)
  bool     invert;       // true jika arah terbalik
  uint32_t period_ms;    // periode minimum antar update

  // --- state ---
  int32_t  raw;
  float    mv;
  float    filteredMv;
  float    angleDeg;
  float    velocity;     // deg/s
  bool     initialized;
  float    lastAngle;
  uint32_t lastMs;
} AngleSensor;

// Isi nilai default
void    AngleSensor_Defaults(AngleSensor *s);

void    AngleSensor_Begin(AngleSensor *s);
void    AngleSensor_Update(AngleSensor *s, bool force);

int32_t AngleSensor_ReadRaw(const AngleSensor *s);
float   AngleSensor_ReadMv(const AngleSensor *s);
float   AngleSensor_MvToAngle(const AngleSensor *s, float v);

// kalibrasi
void    AngleSensor_CalibrateMin(AngleSensor *s);
void    AngleSensor_CalibrateMax(AngleSensor *s);
void    AngleSensor_ZeroHere(AngleSensor *s);

// getter
int32_t AngleSensor_GetRaw(const AngleSensor *s);
float   AngleSensor_GetMv(const AngleSensor *s);
float   AngleSensor_GetAngle(const AngleSensor *s);
float   AngleSensor_GetRadians(const AngleSensor *s);
float   AngleSensor_GetVelocity(const AngleSensor *s);

#ifdef __cplusplus
}
#endif

#endif // ANGLE_SENSOR_H