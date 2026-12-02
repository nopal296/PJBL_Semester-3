#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "oled.h"
#include "communication.h"

#include <bts7960.h>
#include <motor_ctrl.h>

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


// bts7960_t motor;
MotorBDC_t motor;

SerialProtocol_t MySerialProtocol;
Dashboard MyDashboard;

uint8_t tx_ACK[11] = {0x01 , 0x02 , 0x03 , 0x04 , 0x05 , 0x06 , 0x07 , 0x08 , 0x09, 0x10 ,0x00};

uint8_t connectFrame[11] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF , 0xFF , 0xFF , 0xFF};

uint8_t rxBuff[11];

uint8_t serialReceive_Connection = 0;
uint8_t packageReady = 0;


int32_t encCount = 0;
int pwmValue = 0;          // nilai PWM dari Serial Monitor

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

void IRAM_ATTR encoderISR() {
  if (digitalRead(18) == HIGH) encCount++;   // arah maju
  else                            encCount--;   // arah mundur
}

void dumpHex(const uint8_t *d, size_t n) {
  Serial.printf("%s [%u]: ", "[RX]", (unsigned)n);
  for (size_t i = 0; i < n; i++) Serial.printf("%02X ", d[i]);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  // Serial.setRxFIFOFull(PACKAGE_LEN);   
  // Serial.setRxTimeout(0);          
  // Serial.onReceive(rxDataCallback , false); 

  // pinMode(19, INPUT_PULLUP);
  // pinMode(18, INPUT_PULLUP);
  motor.RPWM = {25, 0};     // {pin, kanal LEDC}
  motor.LPWM = {26, 1};
  motor.R_EN = 27;          // -1 kalau R_EN disambung ke VCC
  motor.L_EN = 13;          // -1 kalau L_EN disambung ke VCC
  motor.pwm_freq = 20000;   // 20 kHz (tidak berisik)
  motor.pwm_res  = 10;      // 10 bit -> PWM 0..1023

  motor.Encoder.pinA = 18;
  motor.Encoder.pinB = 19;
  motor.Encoder.ppr  = 50;
  motor.Encoder.gear = 1.0;
  motor.Encoder.mode = ENC_X4;

  motor.PID.kp = 5.0f;
  motor.PID.ki = 0.3f;
  motor.PID.kd = 0.0f;
  motor.PID.cfg_windup    = 500;
  motor.PID.cfg_threshold = 2.0f;    // toleransi ±2°
  motor.PID.cfg_maxOutput = 1023;    // sama dengan PWM max (10 bit)
  Motor_Init(&motor);

  // attachInterrupt(digitalPinToInterrupt(19), encoderISR, FALLING);
  // bts7960_init(&motor, 25, 26, 27, 13, 20000 , 10);

  if (!OLED_Init()) {
    while (true) delay(1000);
  }

  OLED_introAnimation();
  OLED_transPixel();
  OLED_transGlitch();

  // while (MySerialProtocol.statusProtocol != CONNECTED) {
  //   OLED_waiting("Waiting Serial");
  //   uint8_t connect_ok = rxValidationData(rxBuff , connectFrame);
  //   // dumpHex(rxBuff , 11);
    
  //   if (connect_ok) {
  //     // Serial.println("Konek OK");
    
  //     MySerialProtocol.statusProtocol = CONNECTED;
  //     Serial.write(tx_ACK, 11);
  //     packageReady = 0;
  //   }
  // }

  OLED_connected();
  delay(500);
}




void loop() {
  

  if (Serial.available()) {
    String input = Serial.readStringUntil('\n');
    input.trim();                       // buang \r, spasi
    if (input.length() > 0) {
      pwmValue = constrain(input.toInt(), -1023, 1023);
      Serial.printf("PWM => => : %d\n", pwmValue);
    }
  }
  // Serial.printf("Encoder : %d\n", motor.Encoder.enc_value);
  Serial.printf("RPM : %f\n", Motor_GetRPM(&motor, 0.001));
  // bts7960_set_speed(&motor, pwmValue);


  MyDashboard.rpm      = Motor_GetRPM(&motor, 0.001);
  MyDashboard.angleDeg = Motor_GetPos(&motor);
  MyDashboard.tempC    = 36.5;
  MyDashboard.mode     = MODE_AUTO;    // MODE_MANUAL / MODE_AUTO / MODE_CALIB
  MyDashboard.status   = ST_RUN;       // ST_IDLE / ST_RUN / ST_WARN / ST_ERROR

  Motor_SetPWM(&motor, PID_GetPWMFiltered(&motor , pwmValue , Motor_GetRPM(&motor, 0.001) , 0.001));
  delay(1);
  // if (packageReady) {
    OLED_Dashboard(MyDashboard , 0);         // aman dipanggil tiap putaran loop()
  //   Serial.write(tx_ACK, 11);
  //   packageReady = 0;  
  // } else {
  //   OLED_waiting("Waiting Data");
  // }
}
