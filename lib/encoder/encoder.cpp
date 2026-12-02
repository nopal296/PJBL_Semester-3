#include "encoder.h"

static portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;

// Tabel transisi quadrature: index = (stateLama << 2) | stateBaru, state = (A<<1)|B
// Urutan maju: 01 -> 11 -> 10 -> 00 -> 01  => +1
static const int8_t QEM[16] = {
   0,  1, -1,  0,
  -1,  0,  0,  1,
   1,  0,  0, -1,
   0, -1,  1,  0
};

static inline uint8_t IRAM_ATTR readAB(encoder_t *e) {
  return (uint8_t)((digitalRead(e->pinA) << 1) | digitalRead(e->pinB));
}

// ---------- ISR ----------
static void IRAM_ATTR isr_x1(void *arg) {
  encoder_t *e = (encoder_t *)arg;
  int8_t step = digitalRead(e->pinB) ? 1 : -1;
  portENTER_CRITICAL_ISR(&encMux);
  e->count += step;
  portEXIT_CRITICAL_ISR(&encMux);
}

static void IRAM_ATTR isr_x2(void *arg) {
  encoder_t *e = (encoder_t *)arg;
  int a = digitalRead(e->pinA);
  int b = digitalRead(e->pinB);
  int8_t step = (a == b) ? 1 : -1;
  portENTER_CRITICAL_ISR(&encMux);
  e->count += step;
  portEXIT_CRITICAL_ISR(&encMux);
}

static void IRAM_ATTR isr_x4(void *arg) {
  encoder_t *e = (encoder_t *)arg;
  portENTER_CRITICAL_ISR(&encMux);
  uint8_t cur = readAB(e);
  e->count += QEM[(e->prevState << 2) | cur];
  e->prevState = cur;
  portEXIT_CRITICAL_ISR(&encMux);
}

// ---------- API ----------
void encoder_init(encoder_t *enc, uint8_t pinA, uint8_t pinB,
                  uint16_t ppr, float gear,
                  encoder_mode_t mode, uint16_t sampleMs) {
  enc->pinA         = pinA;
  enc->pinB         = pinB;
  enc->mode         = mode;
  enc->countsPerRev = (float)ppr * (float)mode * (gear > 0 ? gear : 1.0f);
  enc->dir          = 1;
  enc->sampleMs     = sampleMs > 0 ? sampleMs : 100;
  enc->count        = 0;
  enc->lastCount    = 0;
  enc->rpm          = 0;

  pinMode(pinA, INPUT_PULLUP);
  pinMode(pinB, INPUT_PULLUP);
  enc->prevState = readAB(enc);

  switch (mode) {
    case ENC_X1:
      attachInterruptArg(digitalPinToInterrupt(pinA), isr_x1, enc, RISING);
      break;
    case ENC_X2:
      attachInterruptArg(digitalPinToInterrupt(pinA), isr_x2, enc, CHANGE);
      break;
    case ENC_X4:
    default:
      attachInterruptArg(digitalPinToInterrupt(pinA), isr_x4, enc, CHANGE);
      attachInterruptArg(digitalPinToInterrupt(pinB), isr_x4, enc, CHANGE);
      break;
  }

  enc->lastTime = millis();
}

static int32_t readRawCount(encoder_t *enc) {
  portENTER_CRITICAL(&encMux);
  int32_t c = enc->count;
  portEXIT_CRITICAL(&encMux);
  return c;
}

bool encoder_update(encoder_t *enc) {
  uint32_t now = millis();
  uint32_t dt  = now - enc->lastTime;
  if (dt < enc->sampleMs) return false;

  int32_t c     = readRawCount(enc);
  int32_t delta = c - enc->lastCount;
  enc->lastCount = c;
  enc->lastTime  = now;

  enc->rpm = ((float)(delta * enc->dir) / enc->countsPerRev) * (60000.0f / (float)dt);
  return true;
}

int32_t encoder_get_count(encoder_t *enc) {
  return readRawCount(enc) * enc->dir;
}

float encoder_get_rpm(encoder_t *enc) {
  return enc->rpm;
}

float encoder_get_revolutions(encoder_t *enc) {
  return (float)encoder_get_count(enc) / enc->countsPerRev;
}

float encoder_get_angle_deg(encoder_t *enc) {
  float r = fmodf((float)encoder_get_count(enc), enc->countsPerRev);
  if (r < 0) r += enc->countsPerRev;
  return r / enc->countsPerRev * 360.0f;
}

void encoder_reset(encoder_t *enc) {
  portENTER_CRITICAL(&encMux);
  enc->count = 0;
  portEXIT_CRITICAL(&encMux);
  enc->lastCount = 0;
  enc->rpm       = 0;
  enc->lastTime  = millis();
}

void encoder_set_reverse(encoder_t *enc, bool reverse) {
  enc->dir = reverse ? -1 : 1;
}

void encoder_end(encoder_t *enc) {
  detachInterrupt(digitalPinToInterrupt(enc->pinA));
  if (enc->mode == ENC_X4) detachInterrupt(digitalPinToInterrupt(enc->pinB));
}