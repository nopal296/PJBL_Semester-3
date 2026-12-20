/**
 ******************************************************************************
 * @file    : Motor_ctrl.h
 * @brief   : Motor Controller Library (BTS7960) - versi ESP32 Arduino / PlatformIO
 *            Versi 3 pin: RPWM, LPWM, dan satu pin EN (R_EN + L_EN disatukan)
 ******************************************************************************
 */

//	Script  : NOPAL BDC PWM LIBBRARY V2 (BTS7960, ESP32)
// 	GitHub 	: https://github.com/nopal296
//	Email 	: nouvalkagendra123@gmail.com

#ifndef MOTOR_CTRL_H
#define MOTOR_CTRL_H

#include <Arduino.h>
#include <encoder.h>   // library encoder (lib/encoder)

/* Exported types ------------------------------------------------------------*/

/** @brief Satu kanal PWM. channel hanya dipakai di Arduino core 2.x. */
typedef struct {
	uint8_t pin;		// pin GPIO (RPWM / LPWM)
	uint8_t channel;	// kanal LEDC 0..15 (core 2.x), diabaikan di core 3.x
} MotorPWM_t;

/** @brief Konfigurasi dan state encoder. */
typedef struct {
	// konfigurasi (isi sebelum Motor_Init)
	uint8_t        pinA;
	uint8_t        pinB;
	uint16_t       ppr;		// pulsa per putaran satu channel
	float          gear;		// rasio gearbox (1.0 = tanpa gear)
	encoder_mode_t mode;		// ENC_X1 / ENC_X2 / ENC_X4

	// readonly
	encoder_t enc;
	int32_t   enc_value;
	int32_t   enc_value_prev;
	float     ppr_rasio;		// count per putaran = ppr x mode x gear
} MotorEncoder_t;

/** @brief Gain, state, dan konfigurasi pengendali PID. */
typedef struct {
	float kp;
	float ki;
	float kd;

	float integral; 		// Readonly
	float prev_error; 		// Readonly
	float feedback_filtered;// Readonly

	float cfg_windup;		// Batas anti windup integral (+/-)
	float cfg_threshold;	// Steady state threshold
	float cfg_maxOutput;	// Batas output PID (+/-), 0 = tanpa batas
} MotorPID_t;

/** @brief Objek utama motor DC dengan driver BTS7960. */
typedef struct {
	MotorPWM_t RPWM;		// PWM arah maju
	MotorPWM_t LPWM;		// PWM arah mundur
	int8_t     EN;			// pin enable bersama (R_EN dan L_EN pada modul disambung jadi satu),
					// -1 = tidak dipakai (R_EN dan L_EN langsung ke VCC)
	uint32_t   pwm_freq;	// frekuensi PWM (Hz), mis. 20000
	uint8_t    pwm_res;		// resolusi PWM (bit), mis. 10 -> 0..1023

	MotorEncoder_t Encoder;
	MotorPID_t     PID;

	float target_SP;	// Setpoint Target
	float highStiff_SP;	// Meningkat perlahan
} MotorBDC_t;

/* Exported functions --------------------------------------------------------*/

void  Motor_Init (MotorBDC_t *Mtr);                 // panggil sekali di setup()
void  Motor_Enable (MotorBDC_t *Mtr , uint8_t enable);
void  Motor_SetPWM (MotorBDC_t *Mtr , int16_t PWM);  // + maju, - mundur, 0 stop
void  Motor_Brake (MotorBDC_t *Mtr);
int16_t Motor_MaxPWM (MotorBDC_t *Mtr);             // nilai PWM maksimal (2^res - 1)

float Motor_GetPos (MotorBDC_t *Mtr);               // derajat
float Motor_PosResetPoint (MotorBDC_t *Mtr , float sudut);
float Motor_GetRPM (MotorBDC_t *Mtr , float dt);    // dt dalam detik

float PID_GetPWM (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt);
float PID_GetPWMFiltered (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt);
void  Motor_GenerateHighStiffSP (MotorBDC_t *Mtr , float step_angle);
float Motor_GetLength (MotorBDC_t *Mtr , float radius);
#endif /* MOTOR_CTRL_H */