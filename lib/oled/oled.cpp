#include "oled.h"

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

OLED_Status OLED_Init (Adafruit_SSD1306 *disp) {
  Wire.begin(I2C_SDA, I2C_SCL);

  if (!disp->begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    return NOT_CONNECTED;
  }

  disp->clearDisplay();
  
  OLED_SetText( disp, 2);
  disp->setCursor(0, 0);
  
  
  OLED_DisplayText (disp , "PJBL A8");
  OLED_DisplayText (disp , "SEMESTER 3");
  OLED_SetText(disp , 1);
  OLED_DisplayText (disp , "MINIMUM SYSTEM");
  OLED_ApplyDisplay(disp);
  // disp->clearDisplay();
  // OLED_ApplyDisplay(disp);
  return CONNECTED;
}