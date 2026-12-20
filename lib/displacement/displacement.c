#include "displacement.h"
#include <Arduino.h>

void AngleSensor_Defaults(AngleSensor *s) {
  s->pin         = 34;
  s->samples     = 32;
  s->range_deg   = 340.0f;
  s->mv_min      = 0.0f;
  s->mv_max      = 3300.0f;
  s->zero_deg    = 0.0f;
  s->alpha       = 0.2f;
  s->invert      = false;
  s->period_ms   = 5;

  s->raw         = 0;
  s->mv          = 0;
  s->filteredMv  = 0;
  s->angleDeg    = 0;
  s->velocity    = 0;
  s->initialized = false;
  s->lastAngle   = 0;
  s->lastMs      = 0;
}

void AngleSensor_Begin(AngleSensor *s) {
  analogReadResolution(12);
  analogSetPinAttenuation(s->pin, ADC_11db);   // range ~0 - 3.3V
  pinMode(s->pin, INPUT);
  s->initialized = false;
  s->lastMs = millis();
  AngleSensor_Update(s, true);
}

int32_t AngleSensor_ReadRaw(const AngleSensor *s) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < s->samples; i++) sum += analogRead(s->pin);
  return (int32_t)(sum / s->samples);
}

float AngleSensor_ReadMv(const AngleSensor *s) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < s->samples; i++) sum += analogReadMilliVolts(s->pin);
  return (float)sum / s->samples;
}

float AngleSensor_MvToAngle(const AngleSensor *s, float v) {
  float ratio = (v - s->mv_min) / (s->mv_max - s->mv_min);
  if (ratio < 0.0f) ratio = 0.0f;
  if (ratio > 1.0f) ratio = 1.0f;
  if (s->invert) ratio = 1.0f - ratio;
  return ratio * s->range_deg - s->zero_deg;
}

void AngleSensor_Update(AngleSensor *s, bool force) {
  uint32_t now = millis();
  uint32_t dt  = now - s->lastMs;
  if (!force && dt < s->period_ms) return;

  s->raw = AngleSensor_ReadRaw(s);
  s->mv  = AngleSensor_ReadMv(s);

  if (!s->initialized) {
    s->filteredMv  = s->mv;
    s->angleDeg    = AngleSensor_MvToAngle(s, s->filteredMv);
    s->lastAngle   = s->angleDeg;
    s->velocity    = 0;
    s->initialized = true;
  } else {
    s->filteredMv += s->alpha * (s->mv - s->filteredMv);
    s->angleDeg    = AngleSensor_MvToAngle(s, s->filteredMv);
    if (dt > 0) s->velocity = (s->angleDeg - s->lastAngle) * 1000.0f / (float)dt;
    s->lastAngle = s->angleDeg;
  }
  s->lastMs = now;
}

void AngleSensor_CalibrateMin(AngleSensor *s) { s->mv_min = AngleSensor_ReadMv(s); }
void AngleSensor_CalibrateMax(AngleSensor *s) { s->mv_max = AngleSensor_ReadMv(s); }

void AngleSensor_ZeroHere(AngleSensor *s) {
  s->zero_deg = 0;
  s->zero_deg = AngleSensor_MvToAngle(s, s->filteredMv);
}

int32_t AngleSensor_GetRaw(const AngleSensor *s)      { return s->raw; }
float   AngleSensor_GetMv(const AngleSensor *s)       { return s->filteredMv; }
float   AngleSensor_GetAngle(const AngleSensor *s)    { return s->angleDeg; }
float   AngleSensor_GetRadians(const AngleSensor *s)  { return s->angleDeg * DEG_TO_RAD; }
float   AngleSensor_GetVelocity(const AngleSensor *s) { return s->velocity; }