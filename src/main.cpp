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
#define PIN_POT       34   // potensiometer / sensor sudut (ADC1)




// ----- sensor sudut (WDD35D4-5K) -----
#define POT_SUDUT_LISTRIK  345.0f   // sudut listrik pot (derajat)
#define POT_VCC_MV         3300.0f  // tegangan suplai pot (ukur pakai multimeter, misal 3280)
#define POT_N_RATA         16       // jumlah sampel rata-rata tiap baca
#define KAL_SAMPEL         200      // jumlah sampel saat kalibrasi
#define KAL_TUNGGU_MS      2000     // tunggu pendulum diam sebelum kalibrasi
#define ARAH_SUDUT         1.0f     // ganti -1.0f kalau arah + / - terbalik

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
float POT_OFFSET = 0;   // sudut pot (derajat) saat pendulum MENGGANTUNG


float DATA_CALIB = 0;
float DATA_POS_MM = 0;
float DATA_ANGLE_DEG = 0;
float DATA_POS_SET_MM = 0;

float DATA_KP_IN = 0;
float DATA_KD_IN = 0;
float DATA_KP_OUT = 0;
float DATA_KD_OUT = 0;

// baca sudut mentah pot (0..345 derajat), rata-rata beberapa sampel
float readDeg() {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < POT_N_RATA; i++) {
    sum += analogReadMilliVolts(PIN_POT);   // sudah dikalibrasi pabrik ESP32
  }
  float mv = (float)sum / POT_N_RATA;
  return (mv / POT_VCC_MV) * POT_SUDUT_LISTRIK;
}

// bungkus sudut ke rentang -180..180
float wrap180(float a) {
  while (a > 180.0f)  a -= 360.0f;
  while (a < -180.0f) a += 360.0f;
  return a;
}

float kalibrasi(uint16_t sample) {
  float sum = 0;
  for (uint16_t i = 0; i < sample; i++) {
    sum += readDeg();
    delay(2);                           // jeda kecil antar sampel
  }
  return sum / sample;
}

float bacaSudut() {
  float th = (readDeg() - POT_OFFSET) * ARAH_SUDUT + 180.0f;
  return wrap180(th);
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
  motor.Encoder.ppr  = 1090;       // isi sesuai spesifikasi encoder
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
  DATA_POS_MM = Motor_GetLength(&motor, 1.8f);
  DATA_ANGLE_DEG = 90;
  DATA_CALIB = 0.0f;
  DATA_POS_SET_MM = 90.0f;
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
  

  dash.rawAngle = analogRead(PIN_POT);              // atau (int32_t)mv
  dash.rawPos   = encoder_get_count(&motor.Encoder.enc);           // sesuaikan nama fungsi encoder di motor_ctrl
  dash.calibAdc = 0;   
  dash.angleDeg = DATA_ANGLE_DEG;                  // 0 = tegak
  dash.posMm    = DATA_POS_SET_MM;
  dash.calibPos = DATA_CALIB;

  TELEM_SERIAL( );
  switch (MODE) {
    case MODE_STOP : {
      dash.mode = MODE_STOP;
    } break;
    case MODE_CALIB_REST : {
      dash.mode = MODE_CALIB_REST;
      
      DATA_CALIB = 0.0f;
      DATA_POS_SET_MM = 0.0f;
      encoder_reset(motor.Encoder);
    } break;
    case MODE_CALIB_SET : {
      dash.mode = MODE_CALIB_SET ;
      
      DATA_CALIB = DATA_POS_SET_MM / 2;
      Motor_SetPWM(PID_GetPWM (&motor , DATA_CALIB  , DATA_POS_MM , 0.005));
    } break;
    case MODE_BALANCE : {
      dash.mode = MODE_BALANCE;
    } break;
    case MODE_SWING_UP : {
      dash.mode = MODE_SWING_UP;
    }break;
  }
  OLED_Dashboard(dash, 200);
  
  


  
  
  
  
  delay(5);
  // static uint32_t tLast = 0;
  // if (millis() - tLast >= UPDATE_MS) {
  //   tLast = millis();
  //   Serial.printf("pot=%.2f  sudut=%.2f deg  pos=%.2f\n", rawDeg, sudut, posRail);
  //   tampilOLED(sudut, posRail, rawDeg);
  // }
}