#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "oled.h"
#include "communication.h"

#define PACKAGE_LEN 11

typedef enum {
  NOT_CONNECTED,
  CONNECTED
} StatusProtocol;

typedef enum {
  READY,
  WAITING
} StatusPackage;

typedef struct {
  StatusProtocol statusProtocol;
  StatusPackage statusPackage;

  uint8_t rxBuff[11];
  uint8_t txBuff[11];
} SerialProtocol_t;

SerialProtocol_t MySerialProtocol;
Dashboard MyDashboard;

uint8_t tx_ACK[11] = {0x01 , 0x02 , 0x03 , 0x04 , 0x05 , 0x06 , 0x07 , 0x08 , 0x09, 0x10 ,0x00};

uint8_t connectFrame[11] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF , 0xFF , 0xFF , 0xFF};

uint8_t rxBuff[11];
uint8_t serialReceive_Connection = 0;
uint8_t packageReady = 0;




void rxDataCallback () {
  while (Serial.available() >= PACKAGE_LEN) {
    if (!packageReady) {
      Serial.readBytes(rxBuff, PACKAGE_LEN);
      packageReady = 1;
    } else {
      break;                       
    }
  }
}

void dumpHex(const uint8_t *d, size_t n) {
  Serial.printf("%s [%u]: ", "[RX]", (unsigned)n);
  for (size_t i = 0; i < n; i++) Serial.printf("%02X ", d[i]);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  Serial.setRxFIFOFull(PACKAGE_LEN);   
  Serial.setRxTimeout(0);          
  Serial.onReceive(rxDataCallback , false); 

  if (!OLED_Init()) {
    while (true) delay(1000);
  }

  OLED_introAnimation();
  OLED_transPixel();
  OLED_transGlitch();

  while (MySerialProtocol.statusProtocol != CONNECTED) {
    OLED_waiting("Waiting Serial");
    uint8_t connect_ok = rxValidationData(rxBuff , connectFrame);
    dumpHex(rxBuff , 11);
    
    if (connect_ok) {
      Serial.println("Konek OK");
    
      MySerialProtocol.statusProtocol = CONNECTED;
      Serial.write(tx_ACK, 11);
      packageReady = 0;
    }
  }

  OLED_connected();
  delay(500);
}

void loop() {
  MyDashboard.rpm      = 1234;
  MyDashboard.angleDeg = 90.5;
  MyDashboard.tempC    = 36.5;
  MyDashboard.mode     = MODE_AUTO;    // MODE_MANUAL / MODE_AUTO / MODE_CALIB
  MyDashboard.status   = ST_RUN;       // ST_IDLE / ST_RUN / ST_WARN / ST_ERROR

  if (packageReady) {
    OLED_Dashboard(MyDashboard , 10);         // aman dipanggil tiap putaran loop()
    packageReady = 0;
  } else {
    OLED_waiting("Waiting Data");
  }  
}

