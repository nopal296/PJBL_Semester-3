#include "oled.h"

const char *APP_NAME = "PJBL A8";        
const char *APP_SUB  = "ESP32 Minimum System";

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

void OLED_SetText (Adafruit_SSD1306 *disp , uint8_t textSize) {
  disp->setTextSize(textSize);
  disp->setTextColor(SSD1306_WHITE);
}

void OLED_DisplayText (Adafruit_SSD1306 *disp , String Text) {
  disp->println(Text);
}

void OLED_ApplyDisplay (Adafruit_SSD1306 *disp) {
  disp->display();
}

uint8_t OLED_Init () {
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    return 0;;
  }
  return 1;
}

void drawCentered(const String &text, int y, uint8_t size = 1) {
  int16_t x1, y1;
  uint16_t w, h;
  display.setTextSize(size);
  display.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  display.setCursor((SCREEN_W - w) / 2, y);
  display.print(text);
}

void OLED_introAnimation() {
  display.setTextColor(SSD1306_WHITE);
  display.clearDisplay();
  display.display();
  // a) Lingkaran melebar dari tengah
  for (int r = 2; r <= 44; r += 3) {
    display.clearDisplay();
    display.drawCircle(SCREEN_W / 2, SCREEN_H / 2, r, SSD1306_WHITE);
    if (r > 12) display.drawCircle(SCREEN_W / 2, SCREEN_H / 2, r - 10, SSD1306_WHITE);
    display.display();
    delay(25);
  }

  // b) Nama aplikasi muncul huruf demi huruf (efek mengetik)
  String name = APP_NAME;
  for (size_t i = 1; i <= name.length(); i++) {
    display.clearDisplay();
    drawCentered(name.substring(0, i), 18, 2);
    display.display();
    delay(130);
  }

  // c) Garis bawah menyapu dari tengah ke kiri-kanan
  for (int w = 0; w <= 100; w += 4) {
    display.clearDisplay();
    drawCentered(name, 18, 2);
    display.drawFastHLine(SCREEN_W / 2 - w / 2, 42, w, SSD1306_WHITE);
    display.display();
    delay(12);
  }

  // d) Sub judul / versi
  drawCentered(APP_SUB, 50, 1);
  display.display();
  delay(1200);
}

void OLED_waiting(const char *teks) {
  static uint8_t f = 0;

  display.clearDisplay();
  display.setTextSize(1);

  // Teks + titik (. .. ...)
  display.setCursor(10, 16);
  display.print(teks);
  for (uint8_t i = 0; i < f % 4; i++) display.print(".");

  // Bar loading: kotak kecil berjalan bolak-balik
  display.drawRect(10, 38, 108, 10, SSD1306_WHITE);   // bingkai
  int x = (f * 6) % 96;                               // posisi kotak
  display.fillRect(12 + x, 40, 12, 6, SSD1306_WHITE); // kotak berjalan

  display.display();
  f++;
  delay(50);

}

void OLED_transPixel() {
  const int cols = 32, rows = 16, total = cols * rows;   // kotak 4x4 piksel
  static uint16_t idx[512];
  for (int i = 0; i < total; i++) idx[i] = i;
  for (int i = total - 1; i > 0; i--) {                  // acak urutan
    int j = random(i + 1);
    uint16_t t = idx[i]; idx[i] = idx[j]; idx[j] = t;
  }
  for (int i = 0; i < total; i++) {
    display.fillRect((idx[i] % cols) * 4, (idx[i] / cols) * 4, 4, 4, SSD1306_BLACK);
    if (i % 24 == 23) { display.display(); delay(15); }
  }
  display.display();
}

void OLED_transGlitch() {
  static uint8_t simpan[SCREEN_W * SCREEN_H / 8];
  uint8_t *b = display.getBuffer();
  memcpy(simpan, b, sizeof(simpan));          // simpan gambar yang bersih

  for (int f = 8; f >= 0; f--) {
    memcpy(b, simpan, sizeof(simpan));        // mulai dari gambar bersih
    for (int k = 0; k < f; k++) {             // makin sedikit garis rusaknya
      display.fillRect(0, random(SCREEN_H), SCREEN_W, random(1, 5),
                       random(2) ? SSD1306_WHITE : SSD1306_BLACK);
    }
    display.invertDisplay(f > 5 && f % 2);    // kedip invert di awal saja
    display.display();
    delay(50);
  }
  display.invertDisplay(false);
}

void garisTebal(int x0, int y0, int x1, int y1) {
  display.drawLine(x0,     y0,     x1,     y1,     SSD1306_WHITE);
  display.drawLine(x0 + 1, y0,     x1 + 1, y1,     SSD1306_WHITE);
  display.drawLine(x0,     y0 + 1, x1,     y1 + 1, SSD1306_WHITE);
}

void OLED_connected() {
  const int cx = 64, cy = 26, R = 20;      // pusat dan radius lingkaran logo

  // 1. Lingkaran membesar
  for (int r = 2; r <= R; r += 3) {
    display.clearDisplay();
    display.drawCircle(cx, cy, r, SSD1306_WHITE);
    display.display();
    delay(20);
  }

  // Titik centang: A -> B -> C
  const int ax = 54, ay = 26;
  const int bx = 61, by = 33;
  const int px = 75, py = 19;

  // 2. Garis pendek centang (A ke B)
  for (int s = 0; s <= 6; s++) {
    display.clearDisplay();
    display.drawCircle(cx, cy, R, SSD1306_WHITE);
    garisTebal(ax, ay, ax + (bx - ax) * s / 6, ay + (by - ay) * s / 6);
    display.display();
    delay(40);
  }

  // 3. Garis panjang centang (B ke C)
  for (int s = 0; s <= 10; s++) {
    display.clearDisplay();
    display.drawCircle(cx, cy, R, SSD1306_WHITE);
    garisTebal(ax, ay, bx, by);
    garisTebal(bx, by, bx + (px - bx) * s / 10, by + (py - by) * s / 10);
    display.display();
    delay(30);
  }

  // 4. Teks muncul di bawah logo
  display.setTextSize(1);
  display.setCursor(37, 52);
  display.print("Connected");
  display.display();
}


inline const char *dashModeName(uint8_t m) {
  switch (m) {
    case MODE_MANUAL: return "MANUAL";
    case MODE_AUTO:   return "AUTO";
    case MODE_CALIB:  return "CALIB";
    default:          return "?";
  }
}
 
inline const char *dashStatusName(uint8_t s) {
  switch (s) {
    case ST_IDLE:  return "IDLE";
    case ST_RUN:   return "RUN";
    case ST_WARN:  return "WARN";
    case ST_ERROR: return "ERROR";
    default:       return "?";
  }
}
 
void OLED_Dashboard(const Dashboard &v, uint32_t periodMs) {
  static uint32_t lastDraw = 0;
  const uint32_t now = millis();
  if (now - lastDraw < periodMs) return;
  lastDraw = now;
 
  char buf[16];
  const bool blinkOff = ((now / 300) % 2) == 1;   // untuk kedip WARN/ERROR
 
  display.clearDisplay();
 
  // ---- Bar judul: mode (kiri) dan status (kanan) ----
  display.fillRect(0, 0, 128, 11, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setTextSize(1);
  display.setCursor(3, 2);
  display.print("MODE:");
  display.print(dashModeName(v.mode));
 
  const char *st = dashStatusName(v.status);
  const bool statusBlink = (v.status == ST_WARN || v.status == ST_ERROR);
  if (!(statusBlink && blinkOff)) {
    display.setCursor(128 - (int)strlen(st) * 6 - 3, 2);
    display.print(st);
  }
  display.setTextColor(SSD1306_WHITE);
 
  // ---- Kiri: RPM ----
  display.setTextSize(1);
  display.setCursor(3, 17);
  display.print("RPM");
  snprintf(buf, sizeof(buf), "%ld", lroundf(v.rpm));
  display.setTextSize(2);
  display.setCursor(3, 27);
  display.print(buf);
 
  // ---- Pemisah ----
  display.drawFastVLine(64, 13, 32, SSD1306_WHITE);
  display.drawFastHLine(0, 45, 128, SSD1306_WHITE);
 
  // ---- Kanan: sudut ----
  display.setTextSize(1);
  display.setCursor(68, 17);
  display.print("ANGLE deg");
  snprintf(buf, sizeof(buf), "%.1f", v.angleDeg);
  display.setTextSize(2);
  display.setCursor(68, 27);
  display.print(buf);
 
  // ---- Suhu: label, nilai rata kanan, bar ----
  display.setTextSize(1);
  display.setCursor(3, 48);
  display.print("TEMP");
 
  if (isnan(v.tempC)) snprintf(buf, sizeof(buf), "-- C");
  else                snprintf(buf, sizeof(buf), "%.1f C", v.tempC);
  display.setCursor(128 - (int)strlen(buf) * 6 - 3, 48);
  display.print(buf);
 
  display.drawRect(0, 57, 128, 7, SSD1306_WHITE);
  if (!isnan(v.tempC)) {
    float t = constrain(v.tempC, DASH_TEMP_BAR_MIN, DASH_TEMP_BAR_MAX);
    int w = (int)((t - DASH_TEMP_BAR_MIN) / (DASH_TEMP_BAR_MAX - DASH_TEMP_BAR_MIN) * 124.0f);
    const bool hot = v.tempC >= DASH_TEMP_WARN;
    if (!(hot && blinkOff)) display.fillRect(2, 59, w, 3, SSD1306_WHITE);
  }
 
  display.display();
}