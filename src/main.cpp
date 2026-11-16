#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "oled.h"

#define BUILTIN_LED 2

uint8_t connectFrame[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
uint8_t rxBuff [8];

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

bool rxValidationData (uint8_t rxBuff[8] , uint8_t expectedData[8]) {
  for(int i = 0; i < 8; i++){
      if (rxBuff[i] != expectedData[i]){
        return false;
      }
  }
  return true;
}


void displayDataRx (uint8_t rxBuff[8]) {
  for(uint8_t i = 0; i < 8; i++){
    String text = "Data " + String(i) + " : " + String(rxBuff[i]);
    OLED_DisplayText (&display , text);
  }
  OLED_ApplyDisplay(&display);
}


void setup() {
  Serial.begin(115200);
  OLED_Init(&display);
  pinMode(BUILTIN_LED, OUTPUT);

  delay(1000);
  display.clearDisplay();
  OLED_ApplyDisplay(&display);

}



void loop() {
  display.clearDisplay();
  
  if (Serial.available() >= 8) {
    Serial.readBytes(rxBuff, 8);
    display.setCursor(0, 0);
    displayDataRx(rxBuff);
  } else {
    display.setCursor(0, 0);
    display.clearDisplay();
    OLED_ApplyDisplay(&display);
  }

  bool res = rxValidationData(rxBuff , connectFrame);
  
  if (res) {
    digitalWrite(BUILTIN_LED, HIGH);
    Serial.write(rxBuff, 8);
  }else {
    digitalWrite(BUILTIN_LED, LOW);
  }

  delay(100);
}