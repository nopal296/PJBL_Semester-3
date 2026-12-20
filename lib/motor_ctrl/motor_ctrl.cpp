/**
 ******************************************************************************
 * @file    : Motor_ctrl.cpp
 * @brief   : Motor Controller Library (BTS7960) - versi ESP32 Arduino / PlatformIO
 *            Versi 3 pin: RPWM, LPWM, dan satu pin EN (R_EN + L_EN disatukan)
 ******************************************************************************
 */
#define MOTOR_PI 3.14159265358979f
//	Script  : NOPAL BDC PWM LIBBRARY V2 (BTS7960, ESP32)
// 	GitHub 	: https://github.com/nopal296
//	Email 	: nouvalkagendra123@gmail.com

#include "motor_ctrl.h"
#include <math.h>

// Arduino-ESP32 core 3.x mengganti API LEDC
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  #define MOTOR_LEDC_V3 1
#else
  #define MOTOR_LEDC_V3 0
#endif

/* Private helpers -----------------------------------------------------------*/

static void pwm_setup (MotorPWM_t *p , uint32_t freq , uint8_t res) {
#if MOTOR_LEDC_V3
	ledcAttach(p->pin, freq, res);
#else
	ledcSetup(p->channel, freq, res);
	ledcAttachPin(p->pin, p->channel);
#endif
}

static void pwm_write (MotorBDC_t *Mtr , MotorPWM_t *p , uint32_t duty) {
	uint32_t maxDuty = (1UL << Mtr->pwm_res) - 1;
	if (duty > maxDuty) duty = maxDuty;
#if MOTOR_LEDC_V3
	ledcWrite(p->pin, duty);
#else
	ledcWrite(p->channel, duty);
#endif
}

static void en_write (int8_t pin , uint8_t level) {
	if (pin >= 0) digitalWrite(pin, level);
}

/* Driver --------------------------------------------------------------------*/

void Motor_Init (MotorBDC_t *Mtr) {
	if (Mtr->pwm_freq == 0) Mtr->pwm_freq = 20000;
	if (Mtr->pwm_res  == 0) Mtr->pwm_res  = 10;

	pwm_setup(&Mtr->RPWM, Mtr->pwm_freq, Mtr->pwm_res);
	pwm_setup(&Mtr->LPWM, Mtr->pwm_freq, Mtr->pwm_res);
	pwm_write(Mtr, &Mtr->RPWM, 0);
	pwm_write(Mtr, &Mtr->LPWM, 0);

	if (Mtr->EN >= 0) pinMode(Mtr->EN, OUTPUT);

	MotorEncoder_t *e = &Mtr->Encoder;
	encoder_init(&e->enc, e->pinA, e->pinB, e->ppr, e->gear > 0 ? e->gear : 1.0f, e->mode ? e->mode : ENC_X4, 100);
	e->ppr_rasio      = e->enc.countsPerRev;
	e->enc_value      = 0;
	e->enc_value_prev = 0;

	Motor_Enable(Mtr, 1);
}

void Motor_Enable (MotorBDC_t *Mtr , uint8_t enable) {
	en_write(Mtr->EN, enable ? HIGH : LOW);	// satu pin untuk R_EN dan L_EN
}

int16_t Motor_MaxPWM (MotorBDC_t *Mtr) {
	return (int16_t)((1UL << Mtr->pwm_res) - 1);
}

/**
 * PWM > 0 : RPWM = |PWM|, LPWM = 0
 * PWM < 0 : RPWM = 0,     LPWM = |PWM|
 * PWM = 0 : keduanya 0
 * Kanal yang harus mati dinolkan dulu.
 */
void Motor_SetPWM (MotorBDC_t *Mtr , int16_t PWM) {
	uint32_t duty = (PWM < 0) ? (uint32_t)(-(int32_t)PWM) : (uint32_t)PWM;

	if (PWM > 0) {
		pwm_write(Mtr, &Mtr->LPWM, 0);
		pwm_write(Mtr, &Mtr->RPWM, duty);
	} else if (PWM < 0) {
		pwm_write(Mtr, &Mtr->RPWM, 0);
		pwm_write(Mtr, &Mtr->LPWM, duty);
	} else {
		pwm_write(Mtr, &Mtr->RPWM, 0);
		pwm_write(Mtr, &Mtr->LPWM, 0);
	}
}

void Motor_Brake (MotorBDC_t *Mtr) {
	pwm_write(Mtr, &Mtr->RPWM, 0);
	pwm_write(Mtr, &Mtr->LPWM, 0);
	Motor_Enable(Mtr, 1);
}

/* Setpoint ------------------------------------------------------------------*/

void Motor_GenerateHighStiffSP (MotorBDC_t *Mtr , float step_angle) {
	float different = Mtr->target_SP - Mtr->highStiff_SP;

	if (fabsf(different) > step_angle) {
		if (Mtr->target_SP > Mtr->highStiff_SP) {
			Mtr->highStiff_SP += step_angle;
			if (Mtr->highStiff_SP > Mtr->target_SP) Mtr->highStiff_SP = Mtr->target_SP;
		} else {
			Mtr->highStiff_SP -= step_angle;
			if (Mtr->highStiff_SP < Mtr->target_SP) Mtr->highStiff_SP = Mtr->target_SP;
		}
	} else {
		Mtr->highStiff_SP = Mtr->target_SP;
	}
}

/* PID -----------------------------------------------------------------------*/

static void pid_clamp_integral (MotorPID_t *pid) {
	if (pid->cfg_windup > 0) {
		if (pid->integral >  pid->cfg_windup) pid->integral =  pid->cfg_windup;
		if (pid->integral < -pid->cfg_windup) pid->integral = -pid->cfg_windup;
	}
}

static float pid_clamp_output (MotorPID_t *pid , float out) {
	if (pid->cfg_maxOutput > 0) {
		if (out >  pid->cfg_maxOutput) out =  pid->cfg_maxOutput;
		if (out < -pid->cfg_maxOutput) out = -pid->cfg_maxOutput;
	}
	return out;
}

float PID_GetPWM (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt) {
	float error = setpoint_deg - feedback_deg;

	if (fabsf(error) < Mtr->PID.cfg_threshold) {
		Mtr->PID.prev_error = 0;
		return 0;
	}

	float proportional = error * Mtr->PID.kp;

	Mtr->PID.integral += error * dt;
	pid_clamp_integral(&Mtr->PID);
	float integral = Mtr->PID.integral * Mtr->PID.ki;

	float derivative = ((error - Mtr->PID.prev_error) / dt) * Mtr->PID.kd;
	Mtr->PID.prev_error = error;

	return pid_clamp_output(&Mtr->PID, proportional + integral + derivative);
}

float PID_GetPWMFiltered (MotorBDC_t *Mtr , float setpoint_deg , float feedback_deg , float dt) {
	Mtr->PID.feedback_filtered = (0.85f * Mtr->PID.feedback_filtered) + (0.15f * feedback_deg);
	float error = setpoint_deg - Mtr->PID.feedback_filtered;

	if ((error > 0 && Mtr->PID.prev_error < 0) || (error < 0 && Mtr->PID.prev_error > 0)) {
		Mtr->PID.integral = 0;
	}

	if (fabsf(error) < Mtr->PID.cfg_threshold) {
		Mtr->PID.prev_error = 0;
		return 0;
	}

	float proportional = error * Mtr->PID.kp;

	Mtr->PID.integral += error * dt;
	pid_clamp_integral(&Mtr->PID);
	float integral = Mtr->PID.integral * Mtr->PID.ki;

	float derivative = ((error - Mtr->PID.prev_error) / dt) * Mtr->PID.kd;
	Mtr->PID.prev_error = error;

	return pid_clamp_output(&Mtr->PID, proportional + integral + derivative);
}

/* Encoder -------------------------------------------------------------------*/

float Motor_PosResetPoint (MotorBDC_t *Mtr , float sudut) {
	encoder_reset(&Mtr->Encoder.enc);
	Mtr->Encoder.enc_value      = 0;
	Mtr->Encoder.enc_value_prev = 0;
	return sudut - 360.0f;
}

float Motor_GetPos (MotorBDC_t *Mtr) {
	Mtr->Encoder.enc_value = encoder_get_count(&Mtr->Encoder.enc);
	return (float)Mtr->Encoder.enc_value / Mtr->Encoder.ppr_rasio * 360.0f;
}

float Motor_GetLength (MotorBDC_t *Mtr , float radius) {
	float angle_deg = Motor_GetPos(Mtr);
	return angle_deg * (MOTOR_PI / 180.0f) * radius;
}

float Motor_GetRPM (MotorBDC_t *Mtr , float dt) {
	int32_t now   = encoder_get_count(&Mtr->Encoder.enc);
	int32_t delta = now - Mtr->Encoder.enc_value_prev;
	Mtr->Encoder.enc_value      = now;
	Mtr->Encoder.enc_value_prev = now;
	return ((float)delta / Mtr->Encoder.ppr_rasio) * (60.0f / dt);
}