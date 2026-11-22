#ifndef OLED_H
#define OLED_H

#include <Arduino.h>         
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_W   128
#define SCREEN_H   64
#define OLED_ADDR  0x3C      
#define SDA_PIN    21
#define SCL_PIN    22

#define I2C_SDA 21
#define I2C_SCL 22

// Pengaturan bar suhu
#define DASH_TEMP_BAR_MIN  0.0f     // ujung kiri bar
#define DASH_TEMP_BAR_MAX  100.0f   // ujung kanan bar
#define DASH_TEMP_WARN     70.0f    // di atas ini bar berkedip

enum DashMode   : uint8_t { MODE_MANUAL = 0, MODE_AUTO = 1, MODE_CALIB = 2 };
enum DashStatus : uint8_t { ST_IDLE = 0, ST_RUN = 1, ST_WARN = 2, ST_ERROR = 3 };
 
// Struct yang tinggal kamu isi
struct Dashboard {
  float   rpm      = 0;         // kecepatan (boleh negatif)
  float   angleDeg = 0;         // sudut 0..360
  float   tempC    = NAN;       // suhu, NAN = belum terbaca
  uint8_t mode     = MODE_AUTO;
  uint8_t status   = ST_IDLE;
};

// ====== Prototype fungsi ======
void OLED_SetText(Adafruit_SSD1306 *disp, uint8_t textSize);
void OLED_DisplayText(Adafruit_SSD1306 *disp, String Text);
void OLED_ApplyDisplay(Adafruit_SSD1306 *disp);
uint8_t OLED_Init();

void OLED_introAnimation();
void OLED_waiting(const char *teks);
void OLED_transPixel();
void OLED_transGlitch();
void garisTebal(int x0, int y0, int x1, int y1);
void OLED_connected();

inline const char *dashModeName(uint8_t m);
inline const char *dashStatusName(uint8_t s);
void OLED_Dashboard(const Dashboard &v, uint32_t periodMs);

#endif