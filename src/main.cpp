#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <motor_ctrl.h>
#include <oled.h>
#include <communication.h>

// ===================== PIN =====================
#define PIN_RPWM      25   // BTS7960 RPWM (arah maju)
#define PIN_LPWM      26   // BTS7960 LPWM (arah mundur)
#define PIN_EN        27   // R_EN dan L_EN disambung jadi satu
#define PIN_ENC_A     19   // encoder A
#define PIN_ENC_B     18   // encoder B

#define PIN_POT            34        // ADC1
#define POT_VCC_MV         3300.0f   // VCC 3.3 V
#define POT_SUDUT_LISTRIK  345.0f    // sudut terbaca WDD35D4-5K
#define POT_N_RATA         16        // rata-rata tiap baca
#define PRINT_MS           100       // interval tampil di Serial

float POT_MV_BAWAH = 0;         

typedef struct {
  uint8_t status;
  uint8_t length;
  uint8_t rxBuff[15];
  uint8_t txBuff[15];
} SerialProtocol_t;

MotorBDC_t motor;
SerialProtocol_t MySerial = {.length = 15};
Dashboard dash;

uint8_t frame_ok[15] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF , 0xFF};


// TELEM DATA
float DATA_CALIB = 0;
float DATA_POS_MM = 0;
float DATA_ANGLE_DEG = 0;

// SET FRAME VAR
float DATA_KP_IN = 0;
float DATA_KI_IN = 0;
float DATA_KD_IN = 0;
float DATA_KP_OUT = 0;
float DATA_KI_OUT = 0;
float DATA_KD_OUT = 0;
float DATA_POS_SET_MM = 0;


float wrap180(float a) {
  while (a > 180.0f)  a -= 360.0f;
  while (a < -180.0f) a += 360.0f;
  return a;
}

float readPotMv() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < POT_N_RATA; i++) sum += analogReadMilliVolts(PIN_POT);
  return (float)sum / POT_N_RATA;
}

float readSudut() {
  float deg = (readPotMv() - POT_MV_BAWAH) / POT_VCC_MV * POT_SUDUT_LISTRIK;
  return wrap180(deg);
}

void kalibrasiSudut() {
  Serial.println("Kalibrasi... diamkan pendulum menggantung");
  OLED_waiting("LET HANGING...");
  delay(2000);
  float sum = 0;
  for (int i = 0; i < 200; i++) { sum += readPotMv(); delay(2); }
  POT_MV_BAWAH = sum / 200;
  // Serial.printf("Selesai. POT_MV_BAWAH = %.1f mV\n", POT_MV_BAWAH);
}

void rxDataCallback () {
  while (Serial.available() >= MySerial.length) {
    Serial.readBytes(MySerial.rxBuff, MySerial.length);
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.setRxFIFOFull(MySerial.length);   
  Serial.setRxTimeout(0);          
  Serial.onReceive(rxDataCallback , false); 

  
  analogReadResolution(12);
  analogSetPinAttenuation(PIN_POT, ADC_11db);   

  if (!OLED_Init()) {
    while (true) {
      Serial.println("OLED tidak ditemukan, cek alamat 0x3C dan kabel");
      delay(1000);
    }
  }
  motor.RPWM.pin     = PIN_RPWM;
  motor.RPWM.channel = 0;          // dipakai hanya di core 2.x
  motor.LPWM.pin     = PIN_LPWM;
  motor.LPWM.channel = 1;
  motor.EN           = PIN_EN;
  motor.pwm_freq     = 20000;
  motor.pwm_res      = 10;

  motor.Encoder.pinA = PIN_ENC_A;
  motor.Encoder.pinB = PIN_ENC_B;
  motor.Encoder.ppr  = 191; //1090       // isi sesuai spesifikasi encoder
  motor.Encoder.gear = 1.0f;
  motor.Encoder.mode = ENC_X4;

  motor.PID.cfg_maxOutput = 980;

  Motor_Init(&motor);

  OLED_introAnimation();
  OLED_transPixel();
  OLED_transGlitch();
  
  while (MySerial.status != 1) {
    OLED_waiting("Waiting Serial");
    if (rxValidationData(MySerial.rxBuff , frame_ok)) {
      MySerial.status = 1;
    }
  }
  OLED_connected();
  delay(500);
  dash.mode     = MODE_STOP;                     // variabel mode milikmu
  DATA_POS_MM = 100;
  DATA_ANGLE_DEG = 90;
  DATA_CALIB = 45;
  DATA_POS_SET_MM = 100;
}

DashMode setMode () {
  DashMode mode;
  switch (MySerial.rxBuff[0]) {
    case 0xFF : {mode = MODE_STOP;}
    break;
    case 0xFE : {mode = MODE_CALIB_REST;}
    break;
    case 0xFD : {mode = MODE_CALIB_SET;}
    break;
    case 0xFC : {mode = MODE_BALANCE;}  
    break;
    case 0xFB : {mode = MODE_SWING_UP;}
    break;
  }
  return mode;
}

void PARSE_SERIAL () {
  uint16_t raw_kp_in = MySerial.rxBuff[1] << 8 | MySerial.rxBuff[2];
  uint16_t raw_ki_in = MySerial.rxBuff[3] << 8 | MySerial.rxBuff[4];
  uint16_t raw_kd_in = MySerial.rxBuff[5] << 8 | MySerial.rxBuff[6];
  uint16_t raw_kp_out = MySerial.rxBuff[7] << 8 | MySerial.rxBuff[8];
  uint16_t raw_ki_out = MySerial.rxBuff[9] << 8 | MySerial.rxBuff[10];
  uint16_t raw_kd_out = MySerial.rxBuff[11] << 8 | MySerial.rxBuff[12];
  uint16_t raw_pos_set = MySerial.rxBuff[13] << 8 | MySerial.rxBuff[14];

  DATA_KP_IN = uint_to_float(raw_kp_in , 0, 200, 16);
  DATA_KI_IN = uint_to_float(raw_ki_in , 0, 200, 16);
  DATA_KD_IN = uint_to_float(raw_kd_in , 0, 200, 16);;
  DATA_KP_OUT = uint_to_float(raw_kp_out , 0, 200, 16);;
  DATA_KI_OUT = uint_to_float(raw_ki_out , 0, 200, 16);;
  DATA_KD_OUT = uint_to_float(raw_kd_out , 0, 200, 16);;
  DATA_POS_SET_MM = uint_to_float(raw_pos_set , -100, 100, 16);;
}

void UPDATE_DASHBOARD () {
  dash.rawAngle = 0;              // atau (int32_t)mv
  dash.rawPos   = encoder_get_count(&motor.Encoder.enc);          // sesuaikan nama fungsi encoder di motor_ctrl
  dash.calibAdc = 0;   
  dash.angleDeg = DATA_ANGLE_DEG;                  // 0 = tegak
  dash.posMm    = DATA_POS_MM;
  dash.calibPos = DATA_CALIB;
}

void TELEM_SERIAL () {
  uint8_t POSITION_H = float_to_uint(DATA_POS_MM , -100, 100, 16) >> 8;
  uint8_t POSITION_L = float_to_uint(DATA_POS_MM , -100, 100, 16);
  uint8_t ANGLE_H = float_to_uint(DATA_ANGLE_DEG , -360, 360, 16) >> 8;
  uint8_t ANGLE_L = float_to_uint(DATA_ANGLE_DEG , -360, 360, 16);
  uint8_t MID_H = float_to_uint(DATA_CALIB , -100, 100, 16) >>8;
  uint8_t MID_L = float_to_uint(DATA_CALIB , -100, 100, 16);
  uint8_t SET_H = float_to_uint(DATA_POS_SET_MM , -100, 100, 16) >>8;
  uint8_t SET_L = float_to_uint(DATA_POS_SET_MM , -100, 100, 16);
  
  uint8_t frame [15] = {0xFA , POSITION_H , POSITION_L , ANGLE_H , ANGLE_L , MID_H , MID_L , SET_H , SET_L};
  Serial.write(frame, 15);
}

void loop() {
  
  DashMode MODE = setMode();
  
  switch (MODE) {
    case MODE_STOP : {
      dash.mode = MODE_STOP;
    } break;
    case MODE_CALIB_REST : {
      Motor_SetPWM(&motor, 0);                 // pastikan motor mati
      if (dash.mode != MODE_CALIB_REST) {      // baru masuk mode ini -> reset SEKALI
        dash.mode = MODE_CALIB_REST;        // encoder_reset + nolkan enc_value
        DATA_CALIB  = 0.0f;
        DATA_POS_MM = 0.0f;
        encoder_reset(&motor.Encoder.enc);
      }
    } break;
    case MODE_CALIB_SET : {
      if (dash.mode == MODE_CALIB_SET) {
        
        Motor_SetPWM(&motor , (int16_t)PID_GetPWM (&motor , DATA_CALIB  , DATA_POS_MM , 0.005));
      } else {
        kalibrasiSudut();
        dash.mode = MODE_CALIB_SET ;
        DATA_CALIB = DATA_POS_MM / 2.0f;
      }
    } break;
    case MODE_BALANCE : {

      dash.mode = MODE_BALANCE;
      PARSE_SERIAL();
    } break;
    case MODE_SWING_UP : {
      dash.mode = MODE_SWING_UP;
      PARSE_SERIAL();
    }break;
  }

  DATA_ANGLE_DEG = readSudut();                  // 0 = tegak
  DATA_POS_MM = Motor_GetLength(&motor , 1.8);
  
  UPDATE_DASHBOARD();
  TELEM_SERIAL();
  OLED_Dashboard(dash, 200);
  
  delay(5);
  // static uint32_t tLast = 0;
  // if (millis() - tLast >= UPDATE_MS) {
  //   tLast = millis();
  //   Serial.printf("pot=%.2f  sudut=%.2f deg  pos=%.2f\n", rawDeg, sudut, posRail);
  //   tampilOLED(sudut, posRail, rawDeg);
  // }
}