/**
 ******************************************************************************
 * @file    : motor_ctrl.h
 * @brief   : Motor Controller Library (BTS7960) - versi ESP32 Arduino / PlatformIO
 *            Versi 3 pin: RPWM, LPWM, dan satu pin EN (R_EN + L_EN disatukan)
 *            + PID posisi + Cascade PD untuk inverted pendulum
 ******************************************************************************
 */
//	Script  : NOPAL BDC PWM LIBBRARY V2 (BTS7960, ESP32)
// 	GitHub 	: https://github.com/nopal296
//	Email 	: nouvalkagendra123@gmail.com

#ifndef MOTOR_CTRL_H
#define MOTOR_CTRL_H

#include <Arduino.h>
#include "encoder.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================== STRUCT ============================== */

/* PWM satu kanal */
typedef struct {
  uint8_t pin;
  uint8_t channel;              // dipakai hanya di core 2.x
} MotorPWM_t;

/* Encoder motor */
typedef struct {
  uint8_t        pinA;
  uint8_t        pinB;
  uint16_t       ppr;           // pulsa per putaran 1 channel
  float          gear;          // rasio gearbox (1.0 kalau encoder di poros keluaran)
  encoder_mode_t mode;          // ENC_X1 / ENC_X2 / ENC_X4

  encoder_t      enc;           // diisi Motor_Init
  float          ppr_rasio;     // count per putaran = ppr * mode * gear
  int32_t        enc_value;
  int32_t        enc_value_prev;
} MotorEncoder_t;

/* PID bawaan */
typedef struct {
  float kp, ki, kd;
  float integral;
  float prev_error;
  float feedback_filtered;

  float cfg_threshold;          // |error| < ini -> output 0
  float cfg_windup;             // batas integral (0 = tanpa batas)
  float cfg_maxOutput;          // batas output   (0 = tanpa batas)
} MotorPID_t;

/* Cascade PD untuk inverted pendulum
 *   OUT : posisi cart -> sudut referensi   (kp_out, kd_out)
 *   IN  : sudut       -> PWM               (kp_in,  kd_in)
 */
typedef struct {
  float kp_in,  kd_in;          // PWM per derajat, PWM per (derajat/detik)
  float kp_out, kd_out;         // derajat per mm, derajat per (mm/detik)

  float cfg_pwmMax;             // batas PWM keluaran        (0 = maks resolusi)
  float cfg_pwmMin;             // kompensasi gesekan motor  (0 = tidak dipakai)
  float cfg_angleRefMax;        // batas sudut referensi OUT (derajat)
  float cfg_alpha;              // filter kecepatan 0..1 (kecil = halus)

  // dipakai internal
  float   angle_prev, pos_prev;
  float   angle_rate, pos_rate; // derajat/detik, mm/detik (sudah difilter)
  float   angle_ref;            // sudut referensi terakhir dari loop OUT
  float   pwm;                  // PWM terakhir
  uint8_t first;
} MotorCascade_t;

/* Motor BDC + BTS7960 */
typedef struct {
  MotorPWM_t     RPWM;
  MotorPWM_t     LPWM;
  int8_t         EN;            // -1 kalau tidak dipakai
  uint32_t       pwm_freq;
  uint8_t        pwm_res;

  MotorEncoder_t Encoder;
  MotorPID_t     PID;
  MotorCascade_t Cascade;

  float          target_SP;
  float          highStiff_SP;
} MotorBDC_t;

/* ============================== FUNGSI ============================== */

/* Driver */
void    Motor_Init   (MotorBDC_t *Mtr);
void    Motor_Enable (MotorBDC_t *Mtr , uint8_t enable);
int16_t Motor_MaxPWM (MotorBDC_t *Mtr);
void    Motor_SetPWM (MotorBDC_t *Mtr , int16_t PWM);          // + maju, - mundur, 0 stop
void    Motor_Brake  (MotorBDC_t *Mtr);

/* Setpoint */
void    Motor_GenerateHighStiffSP (MotorBDC_t *Mtr , float step_angle);

/* PID */
float   PID_GetPWM         (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt);
float   PID_GetPWMFiltered (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt);

/* Cascade pendulum
 *  angle_err_deg : sudut dari posisi TEGAK (0 = tegak, + / - = miring)
 *  pos_mm        : posisi cart sekarang (mm)
 *  pos_set_mm    : posisi cart yang diinginkan (mm)
 *  radius_mm     : jari-jari pulley (mm)
 *  hasil +       : cart ke arah +, sama seperti Motor_SetPWM
 */
void    Cascade_Init    (MotorBDC_t *Mtr);
void    Cascade_SetGain (MotorBDC_t *Mtr , float kp_in , float kd_in , float kp_out , float kd_out);
void    Cascade_Reset   (MotorBDC_t *Mtr);
float   Cascade_GetPWM  (MotorBDC_t *Mtr , float angle_err_deg , float pos_mm , float pos_set_mm , float dt);
float   Cascade_Run     (MotorBDC_t *Mtr , float angle_err_deg , float pos_set_mm , float radius_mm , float dt);

/* Encoder */
float   Motor_PosResetPoint (MotorBDC_t *Mtr , float sudut);
float   Motor_GetPos        (MotorBDC_t *Mtr);                 // derajat poros
float   Motor_GetLength     (MotorBDC_t *Mtr , float radius);  // satuan = satuan radius
float   Motor_GetRPM        (MotorBDC_t *Mtr , float dt);

#ifdef __cplusplus
}
#endif

#endif /* MOTOR_CTRL_H */