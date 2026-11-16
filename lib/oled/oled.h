#ifndef OLED_H
#define OLED_H

#include <Arduino.h>            // untuk tipe String, uint8_t
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDR 0x3C

#define I2C_SDA 21
#define I2C_SCL 22


enum OLED_Status {
  NOT_CONNECTED,
  CONNECTED
};

// ====== Prototype fungsi ======
void OLED_SetText(Adafruit_SSD1306 *disp, uint8_t textSize);
void OLED_DisplayText(Adafruit_SSD1306 *disp, String Text);
void OLED_ApplyDisplay(Adafruit_SSD1306 *disp);
OLED_Status OLED_Init(Adafruit_SSD1306 *disp);

#endif