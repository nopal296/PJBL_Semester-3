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

#define RADIUS_MM          18.0f     // ★ jari-jari pulley dalam MM (semua posisi jadi mm)
#define SUDUT_MULAI        10.0f     // ★ balance mulai kalau batang |miring| < ini
#define SUDUT_JATUH        30.0f     // ★ lebih dari ini = jatuh, motor mati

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

uint8_t  BALANCE_AKTIF = 0;          // ★ 1 = batang sudah ditegakkan, cascade jalan
uint32_t tPrevUs       = 0;          // ★ untuk hitung dt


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

// ★ 0 = tegak, +/- = miring (dipakai cascade)
float errorTegak(float sudut) {
  return wrap180(sudut - 180.0f);
}

void kalibrasiSudut() {
  Serial.println("Kalibrasi... diamkan pendulum menggantung");
  OLED_waiting("LET HANGING...");
  delay(2000);
  float sum = 0;
  for (int i = 0; i < 200; i++) { sum += readPotMv(); delay(2); }
  POT_MV_BAWAH = sum / 200;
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
  motor.RPWM.channel = 0;
  motor.LPWM.pin     = PIN_LPWM;
  motor.LPWM.channel = 1;
  motor.EN           = PIN_EN;
  motor.pwm_freq     = 20000;
  motor.pwm_res      = 10;

  motor.Encoder.pinA = PIN_ENC_A;
  motor.Encoder.pinB = PIN_ENC_B;
  motor.Encoder.ppr  = 191;
  motor.Encoder.gear = 1.0f;
  motor.Encoder.mode = ENC_X4;

  // ★ PID bawaan -> dipakai CALIB-SET (cart ke tengah)
  motor.PID.kp            = 25.5f;    // PWM per mm (coba-coba)
  motor.PID.ki           = 17.5f;
  motor.PID.kd            = 0.5f;
  motor.PID.cfg_threshold = 2.0f;    // |error| < 2 mm dianggap sampai
  motor.PID.cfg_maxOutput = 400;     // pelan saja

  // ★ cascade -> dipakai BALANCE
  motor.Cascade.cfg_pwmMax      = 980;
  motor.Cascade.cfg_pwmMin      = 60;    // kompensasi gesekan
  motor.Cascade.cfg_angleRefMax = 5;     // derajat

  Motor_Init(&motor);
  Cascade_Init(&motor);                  // ★ setelah Motor_Init
  Motor_SetPWM(&motor, 0);               // ★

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
  dash.mode       = MODE_STOP;
  DATA_POS_SET_MM = 0;                   // ★ 0 = tengah rel
  tPrevUs         = micros();            // ★
}

DashMode setMode () {
  DashMode mode = MODE_STOP;             // ★ nilai awal (biar tidak acak)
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
  uint16_t raw_kp_in  = MySerial.rxBuff[1]  << 8 | MySerial.rxBuff[2];
  uint16_t raw_ki_in  = MySerial.rxBuff[3]  << 8 | MySerial.rxBuff[4];
  uint16_t raw_kd_in  = MySerial.rxBuff[5]  << 8 | MySerial.rxBuff[6];
  uint16_t raw_kp_out = MySerial.rxBuff[7]  << 8 | MySerial.rxBuff[8];
  uint16_t raw_ki_out = MySerial.rxBuff[9]  << 8 | MySerial.rxBuff[10];
  uint16_t raw_kd_out = MySerial.rxBuff[11] << 8 | MySerial.rxBuff[12];
  uint16_t raw_pos_set = MySerial.rxBuff[13] << 8 | MySerial.rxBuff[14];

  DATA_KP_IN  = uint_to_float(raw_kp_in , 0, 200, 16);
  DATA_KI_IN  = uint_to_float(raw_ki_in , 0, 200, 16);
  DATA_KD_IN  = uint_to_float(raw_kd_in , 0, 200, 16);
  DATA_KP_OUT = uint_to_float(raw_kp_out , 0, 200, 16);
  DATA_KI_OUT = uint_to_float(raw_ki_out , 0, 200, 16);
  DATA_KD_OUT = uint_to_float(raw_kd_out , 0, 200, 16);
  DATA_POS_SET_MM = uint_to_float(raw_pos_set , -100, 100, 16);

  // ★ kirim gain ke cascade
  Cascade_SetGain(&motor, DATA_KP_IN, DATA_KD_IN, DATA_KP_OUT, DATA_KD_OUT);
}

void UPDATE_DASHBOARD () {
  dash.rawAngle = (int32_t)readPotMv();                  // ★ tegangan pot
  dash.rawPos   = encoder_get_count(&motor.Encoder.enc);
  dash.calibAdc = (int32_t)POT_MV_BAWAH;                 // ★
  dash.angleDeg = DATA_ANGLE_DEG;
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

  // ★ hitung dt asli (detik)
  uint32_t now = micros();
  float dt = (now - tPrevUs) * 1e-6f;
  tPrevUs = now;
  if (dt <= 0 || dt > 0.1f) dt = 0.005f;

  // ★ baca sensor DULU, baru dipakai di switch
  DATA_ANGLE_DEG = readSudut();                      // 0 = menggantung, ±180 = tegak
  DATA_POS_MM    = Motor_GetLength(&motor, RADIUS_MM);
  float err      = errorTegak(DATA_ANGLE_DEG);       // 0 = tegak

  DashMode MODE = setMode();
  
  switch (MODE) {
    case MODE_STOP : {
      dash.mode = MODE_STOP;
      Motor_SetPWM(&motor, 0);                       // ★ motor mati
      BALANCE_AKTIF = 0;
    } break;

    case MODE_CALIB_REST : {
      Motor_SetPWM(&motor, 0);
      if (dash.mode != MODE_CALIB_REST) {            // reset SEKALI
        dash.mode = MODE_CALIB_REST;
        DATA_CALIB  = 0.0f;
        DATA_POS_MM = 0.0f;
        Motor_PosResetPoint(&motor, 0);              // ★ encoder_reset + nolkan enc_value
      }
    } break;

    case MODE_CALIB_SET : {
      if (dash.mode != MODE_CALIB_SET) {             // baru masuk
        kalibrasiSudut();
        dash.mode  = MODE_CALIB_SET;
        DATA_CALIB = DATA_POS_MM / 2.0f;             // tengah rel
      } else if (DATA_CALIB != 0) {
        // ★ sudah sampai tengah -> tengah jadi 0 mm
        if (fabsf(DATA_CALIB - DATA_POS_MM) < 0.5f) {
          Motor_SetPWM(&motor, 0);
          Motor_PosResetPoint(&motor, 0);
          DATA_CALIB = 0;                            // tandai selesai
        } else {
          Motor_SetPWM(&motor , (int16_t)PID_GetPWM(&motor , DATA_CALIB , DATA_POS_MM , dt));
        }
      } else {
        Motor_SetPWM(&motor, 0);                     // ★ selesai, diam
      }
    } break;

    case MODE_BALANCE : {
      dash.mode = MODE_BALANCE;
      PARSE_SERIAL();

      // ★ 1. tunggu batang ditegakkan
      if (!BALANCE_AKTIF) {
        Motor_SetPWM(&motor, 0);
        if (fabsf(err) < SUDUT_MULAI) {
          Cascade_Reset(&motor);
          BALANCE_AKTIF = 1;
        }
      }
      // ★ 2. jatuh -> motor mati, tunggu ditegakkan lagi
      else if (fabsf(err) > SUDUT_JATUH) {
        Motor_SetPWM(&motor, 0);
        BALANCE_AKTIF = 0;
      }
      // ★ 3. seimbangkan
      else {
        Cascade_Run(&motor, err, DATA_POS_SET_MM, RADIUS_MM, dt);
      }
    } break;

    case MODE_SWING_UP : {
      dash.mode = MODE_SWING_UP;
      PARSE_SERIAL();
      Motor_SetPWM(&motor, 0);                       // ★ belum dibuat, motor mati dulu
    } break;
  }

  UPDATE_DASHBOARD();
  TELEM_SERIAL();
  OLED_Dashboard(dash, 200);
  
  delay(5);
}