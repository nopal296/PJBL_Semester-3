#include "oled.h"

#define DASH_SEP_X   66    // posisi garis pemisah label | nilai
#define DASH_ROW_Y0  13    // baris pertama
#define DASH_ROW_H   8     // tinggi tiap baris (font size 1 = 8 px)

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
    case MODE_STOP: return "STOP";
    case MODE_CALIB_REST:  return "CALIB-RESET";
    case MODE_CALIB_SET:  return "CALIB-SET";
    case MODE_BALANCE:  return "BALANCE";
    case MODE_SWING_UP:  return "SWING-UP";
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
static void drawRow(const char *label, const char *value, uint8_t baris) {
  int y = DASH_ROW_Y0 + baris * DASH_ROW_H;

  display.setCursor(2, y);
  display.print(label);

  int16_t x1, y1;
  uint16_t w, h;
  display.getTextBounds(value, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(SCREEN_W - 2 - w, y);
  display.print(value);
}

void OLED_Dashboard(const Dashboard &v, uint32_t periodMs) {
  static uint32_t lastDraw = 0;
  const uint32_t now = millis();
  if (now - lastDraw < periodMs) return;
  lastDraw = now;

  char buf[16];

  display.clearDisplay();
  display.setTextSize(1);

  // ---- Bar judul: mode ----
  display.fillRect(0, 0, SCREEN_W, 11, SSD1306_WHITE);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(3, 2);
  display.print("MODE:");
  display.print(dashModeName(v.mode));
  display.setTextColor(SSD1306_WHITE);

  // ---- Garis pemisah label | nilai ----
  display.drawFastVLine(DASH_SEP_X, 13, SCREEN_H - 13, SSD1306_WHITE);

  // ---- Isi ----
  snprintf(buf, sizeof(buf), "%ld", (long)v.rawAngle);
  drawRow("Raw ADC", buf, 0);

  snprintf(buf, sizeof(buf), "%ld", (long)v.rawPos);
  drawRow("Raw Enc", buf, 1);

  snprintf(buf, sizeof(buf), "%.1f", v.angleDeg);
  drawRow("Sudut(deg)", buf, 2);

  snprintf(buf, sizeof(buf), "%.1f", v.posMm);
  drawRow("Jarak(mm)", buf, 3);

  snprintf(buf, sizeof(buf), "%ld", (long)v.calibAdc);
  drawRow("ADC Calib", buf, 4);

  snprintf(buf, sizeof(buf), "%.1f", v.calibPos);
  drawRow("Calib(mm)", buf, 5);

  display.display();
}