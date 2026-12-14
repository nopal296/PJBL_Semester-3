#include <Arduino.h>
// #include <Wire.h>
// #include <Adafruit_GFX.h>
// #include <Adafruit_SSD1306.h>

// #include "oled.h"
// #include "communication.h"

// #include <bts7960.h>
// #include <motor_ctrl.h>

// #define PACKAGE_LEN 15

// typedef enum {
//   NOT_CONNECTED,
//   PAIR,
//   VERIFIED,
//   CONNECTED
// } StatusProtocol;

// typedef enum {
//   READY,
//   WAITING
// } StatusPackage;

// typedef struct {
//   StatusProtocol statusProtocol;
//   StatusPackage statusPackage;
//   uint8_t length;
//   uint8_t rxBuff[15];
//   uint8_t txBuff[15];
// } SerialProtocol_t;


// // bts7960_t motor;
// MotorBDC_t motor;

// SerialProtocol_t MySerialProtocol = {.length = 11};
// Dashboard MyDashboard;

// uint8_t tx_ACK[15] = {0x00 , 0xFF , 0x00 , 0xFF , 0x00 , 0xFF , 0x00 , 0xFF , 0x00, 0xFF , 0x00 , 0xFF , 0x00 , 0xFF , 0x00};

// uint8_t connectFrame[15] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF};

// uint8_t serialReceive_Connection = 0;
// uint8_t packageReady = 0;


// int32_t encCount = 0;
// int pwmValue = 0;          // nilai PWM dari Serial Monitor

// void rxDataCallback () {
//   if (MySerialProtocol.statusProtocol == PAIR) {
//     OLED_waiting("Konek COK");
//     MySerialProtocol.statusProtocol = CONNECTED;
//   }
//   while (Serial.available() >= MySerialProtocol.length) {
//     if (!packageReady) {
//       Serial.readBytes(MySerialProtocol.rxBuff, MySerialProtocol.length);
//       // Serial.write(tx_ACK, 11);
//       packageReady = 1;
//     } else {
//       break;                       
//     }
//   }
// }

// void dumpHex(const uint8_t *d, size_t n) {
//   Serial.printf("%s [%u]: ", "[RX]", (unsigned)n);
//   for (size_t i = 0; i < n; i++) Serial.printf("%02X ", d[i]);
//   Serial.println();
// }

// int float_to_uint(float x, float x_min, float x_max, int bits) {
// 	float span = x_max - x_min;
// 	float offset = x_min;

// 	if(x > x_max) x = x_max;
// 	else if(x < x_min) x = x_min;

// 	return (int) ((x - offset)*((float)((1<<bits)-1))/span);
// }

// void setup() {
//   Serial.begin(115200);
//   Serial.setRxFIFOFull(MySerialProtocol.length);   
//   Serial.setRxTimeout(0);          
//   Serial.onReceive(rxDataCallback , false); 

//   pinMode(2, OUTPUT);

//   motor.RPWM = {25, 0};     
//   motor.LPWM = {26, 1};
//   motor.R_EN = 27;          
//   motor.L_EN = 13;          
//   motor.pwm_freq = 20000;   
//   motor.pwm_res  = 10;      

//   motor.Encoder.pinA = 18;
//   motor.Encoder.pinB = 19;
//   motor.Encoder.ppr  = 50;
//   motor.Encoder.gear = 1.0;
//   motor.Encoder.mode = ENC_X4;

//   motor.PID.kp = 5.0f;
//   motor.PID.ki = 0.3f;
//   motor.PID.kd = 0.0f;
//   motor.PID.cfg_windup    = 500;
//   motor.PID.cfg_threshold = 2.0f;    // toleransi ±2°
//   motor.PID.cfg_maxOutput = 1023;    // sama dengan PWM max (10 bit)
//   Motor_Init(&motor);

//   if (!OLED_Init()) {
//     while (true) delay(1000);
//   }

//   OLED_introAnimation();
//   OLED_transPixel();
//   OLED_transGlitch();
  
//   while (MySerialProtocol.statusProtocol != CONNECTED) {
//     if (MySerialProtocol.statusProtocol == NOT_CONNECTED) {
//       OLED_waiting("Waiting Serial");
//     }

    
//     if (rxValidationData(MySerialProtocol.rxBuff , connectFrame)) {
//       MySerialProtocol.statusProtocol = PAIR;
//       digitalWrite(2, HIGH);  
//       OLED_waiting("Pairing");
//       delay(100);
//     }
    
//     if (MySerialProtocol.statusProtocol == PAIR) {
//       // Serial.println("Konek OK");
//       Serial.write(tx_ACK, 15);
//       packageReady = 0;
//     }
//   }

//   OLED_connected();
//   delay(500);
// }




// void loop() {
  
//   // ----------------- TEST PROGRAM -----------------
//   // if (Serial.available()) {
//   //   String input = Serial.readStringUntil('\n');
//   //   input.trim();                       // buang \r, spasi
//   //   if (input.length() > 0) {
//   //     pwmValue = constrain(input.toInt(), -1023, 1023);
//   //     Serial.printf("PWM => => : %d\n", pwmValue);
//   //   }
//   // }
//   // // Serial.printf("Encoder : %d\n", motor.Encoder.enc_value);
//   // Serial.printf("RPM : %f\n", Motor_GetRPM(&motor, 0.001));
//   // bts7960_set_speed(&motor, pwmValue);

//   uint8_t pos_H = 0xFF;
//   uint8_t pos_L = 0xFF;
//   uint8_t sudut_H = (float_to_uint(Motor_GetPos(&motor), -720.0 , 720.0 , 16) >> 8) & 0xFF;
//   uint8_t sudut_L = float_to_uint(Motor_GetPos(&motor), -720.0 , 720.0 , 16) & 0xFF;
//   uint8_t rpm_H = 0x00;
//   uint8_t rpm_L = 0x00;
//   uint8_t ADC_H = 0x00;
//   uint8_t ADC_L = 0x00;

//   uint8_t arr [9] = {0xFA , pos_H , pos_L , sudut_H , sudut_L , rpm_H , rpm_L , ADC_H , ADC_L};

//   MyDashboard.rpm      = Motor_GetRPM(&motor, 0.001);
//   MyDashboard.angleDeg = Motor_GetPos(&motor);
//   MyDashboard.tempC    = 36.5;
//   MyDashboard.mode     = MODE_AUTO;    // MODE_MANUAL / MODE_AUTO / MODE_CALIB
//   MyDashboard.status   = ST_RUN;       // ST_IDLE / ST_RUN / ST_WARN / ST_ERROR

//   Motor_SetPWM(&motor, PID_GetPWMFiltered(&motor , pwmValue , Motor_GetRPM(&motor, 0.001) , 0.001));
//   delay(10);
//   // if (packageReady) {
//     OLED_Dashboard(MyDashboard , 0);         // aman dipanggil tiap putaran loop()
//     Serial.write(arr, 11);
//   //   packageReady = 0;  
//   // } else {
//   //   OLED_waiting("Waiting Data");
//   // }
// }


const int LED_PIN = 2;

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED nyala
  delay(1000);                  // tunggu 1 detik
  digitalWrite(LED_PIN, LOW);   // LED mati
  delay(1000);
}