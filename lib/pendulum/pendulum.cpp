#include "pendulum.h"
#include <math.h>

/* Private helpers -----------------------------------------------------------*/

static void pid_reset (MotorPID_t *pid , float feedback) {
	pid->integral          = 0;
	pid->prev_error        = 0;
	pid->feedback_filtered = feedback;	// dipakai sebagai feedback sebelumnya
}

/**
 * PID dengan derivative on measurement (tanpa derivative kick saat setpoint berubah).
 * Output = kp*e + ki*integral(e) - kd*d(feedback)/dt
 */
static float pid_calc (MotorPID_t *pid , float sp , float fb , float dt) {
	float error = sp - fb;

	pid->integral += error * dt;
	if (pid->cfg_windup > 0) {
		if (pid->integral >  pid->cfg_windup) pid->integral =  pid->cfg_windup;
		if (pid->integral < -pid->cfg_windup) pid->integral = -pid->cfg_windup;
	}

	float derivative = -(fb - pid->feedback_filtered) / dt;
	pid->feedback_filtered = fb;
	pid->prev_error        = error;

	float out = pid->kp * error + pid->ki * pid->integral + pid->kd * derivative;

	if (pid->cfg_maxOutput > 0) {
		if (out >  pid->cfg_maxOutput) out =  pid->cfg_maxOutput;
		if (out < -pid->cfg_maxOutput) out = -pid->cfg_maxOutput;
	}
	return out;
}

static void pend_read (Pendulum_t *p) {
	AngleSensor_Update(p->sensor, false);
	p->angle = AngleSensor_GetAngle(p->sensor);
	p->pos   = Motor_GetLength(p->motor, p->pulley_radius_mm);
}

/* Driver --------------------------------------------------------------------*/

void Pendulum_Init (Pendulum_t *p) {
	if (p->dir == 0)             p->dir = 1.0f;
	if (p->max_tilt_deg <= 0)    p->max_tilt_deg = 5.0f;
	if (p->pos_rate_mm_s <= 0)   p->pos_rate_mm_s = 100.0f;
	if (p->angle_limit_deg <= 0) p->angle_limit_deg = 25.0f;

	p->posPID.cfg_maxOutput = p->max_tilt_deg;

	p->mode  = PEND_STOP;
	p->fault = PEND_OK;
	p->pwm_out = 0;

	pend_read(p);
	p->pos_sp    = p->pos;
	p->pos_target = p->pos;
	p->angle_sp  = p->angle_target;
	pid_reset(&p->anglePID, p->angle);
	pid_reset(&p->posPID,   p->pos);
}

void Pendulum_SetMode (Pendulum_t *p , PendMode_t mode) {
	if (mode == PEND_BALANCE) {
		pend_read(p);
		// Jangan mulai kalau pendulum belum dekat posisi tegak
		if (fabsf(p->angle - p->angle_target) > p->angle_limit_deg) {
			p->fault = PEND_FAULT_ANGLE;
			Pendulum_Stop(p);
			return;
		}
		p->fault     = PEND_OK;
		p->pos_sp    = p->pos;			// mulai dari posisi sekarang, tanpa lonjakan
		p->pos_target = p->pos;
		pid_reset(&p->anglePID, p->angle);
		pid_reset(&p->posPID,   p->pos);
		p->mode = PEND_BALANCE;
	} else {
		Pendulum_Stop(p);
	}
}

void Pendulum_Stop (Pendulum_t *p) {
	p->mode    = PEND_STOP;
	p->pwm_out = 0;
	Motor_SetPWM(p->motor, 0);
}

void Pendulum_SetAngle (Pendulum_t *p , float angle_deg)  { p->angle_target = angle_deg; }
void Pendulum_SetPosition (Pendulum_t *p , float pos_mm)  { p->pos_target   = pos_mm; }

void Pendulum_ZeroPosition (Pendulum_t *p) {
	Motor_PosResetPoint(p->motor, 0);
	p->pos        = 0;
	p->pos_sp     = 0;
	p->pos_target = 0;
}

/**
 * Loop kontrol utama. Panggil periodik dengan dt tetap (disarankan 5 ms / 200 Hz).
 */
void Pendulum_Update (Pendulum_t *p , float dt) {
	pend_read(p);

	if (p->mode != PEND_BALANCE) return;

	// ---- Safety ----
	if (fabsf(p->angle - p->angle_target) > p->angle_limit_deg) {
		p->fault = PEND_FAULT_ANGLE;
		Pendulum_Stop(p);
		return;
	}
	if (p->pos_limit_mm > 0 && fabsf(p->pos) > p->pos_limit_mm) {
		p->fault = PEND_FAULT_POS;
		Pendulum_Stop(p);
		return;
	}

	// ---- Ramp setpoint posisi ----
	float step = p->pos_rate_mm_s * dt;
	float diff = p->pos_target - p->pos_sp;
	if      (diff >  step) p->pos_sp += step;
	else if (diff < -step) p->pos_sp -= step;
	else                   p->pos_sp  = p->pos_target;

	// ---- Loop luar: posisi -> offset sudut ----
	p->pos_out  = pid_calc(&p->posPID, p->pos_sp, p->pos, dt);
	p->angle_sp = p->angle_target + p->pos_out;

	// ---- Loop dalam: sudut -> PWM ----
	float u = pid_calc(&p->anglePID, p->angle_sp, p->angle, dt);

	// Arah: pendulum miring ke + harus dikejar kereta ke +
	float pwm = -p->dir * u;

	// Kompensasi deadband
	if (pwm >  0.5f && pwm <  p->min_pwm) pwm =  p->min_pwm;
	if (pwm < -0.5f && pwm > -p->min_pwm) pwm = -p->min_pwm;

	// Batas PWM
	float maxPwm = (float)Motor_MaxPWM(p->motor);
	if (pwm >  maxPwm) pwm =  maxPwm;
	if (pwm < -maxPwm) pwm = -maxPwm;

	p->pwm_out = pwm;
	Motor_SetPWM(p->motor, (int16_t)pwm);
}

/* Getter --------------------------------------------------------------------*/

float Pendulum_GetAngle (const Pendulum_t *p)    { return p->angle; }
float Pendulum_GetPosition (const Pendulum_t *p) { return p->pos; }
float Pendulum_GetPWM (const Pendulum_t *p)      { return p->pwm_out; }