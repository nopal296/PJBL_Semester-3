#ifndef PENDULUM_H
#define PENDULUM_H

#include <Arduino.h>
#include "motor_ctrl.h"
#include "angle_sensor.h"

/* Exported types ------------------------------------------------------------*/

typedef enum {
	PEND_STOP    = 0,
	PEND_BALANCE = 1
} PendMode_t;

typedef enum {
	PEND_OK = 0,
	PEND_FAULT_ANGLE,	// sudut keluar batas (pendulum jatuh)
	PEND_FAULT_POS		// kereta melewati batas rel
} PendFault_t;

/** @brief Objek utama kontrol pendulum terbalik (kereta + pendulum). */
typedef struct {
	// ---- Hardware (isi sebelum Pendulum_Init) ----
	MotorBDC_t  *motor;			// motor + encoder posisi kereta
	AngleSensor *sensor;		// potensiometer sudut pendulum

	// ---- Konfigurasi ----
	float pulley_radius_mm;		// radius pulley untuk konversi putaran -> mm
	float dir;					// +1 / -1, balik arah output motor
	float angle_limit_deg;		// batas jatuh: |angle - angle_target| > limit -> stop
	float pos_limit_mm;			// batas rel: |pos| > limit -> stop
	float max_tilt_deg;			// batas offset sudut dari loop posisi (+/-)
	float pos_rate_mm_s;		// kecepatan ramp setpoint posisi (mm/s)
	int16_t min_pwm;			// kompensasi deadband motor (0 = mati)

	MotorPID_t anglePID;		// loop dalam: sudut -> PWM
	MotorPID_t posPID;			// loop luar : posisi (mm) -> offset sudut (deg)

	// ---- Setpoint ----
	float angle_target;			// sudut tegak (deg), biasanya 0
	float pos_target;			// target posisi akhir (mm)
	float pos_sp;				// setpoint posisi setelah ramp (readonly)
	float angle_sp;				// setpoint sudut ke loop dalam (readonly)

	// ---- State (readonly) ----
	PendMode_t  mode;
	PendFault_t fault;
	float angle;				// deg
	float pos;					// mm
	float pos_out;				// output loop posisi (deg)
	float pwm_out;				// output akhir ke motor
} Pendulum_t;

/* Exported functions --------------------------------------------------------*/

void  Pendulum_Init (Pendulum_t *p);                  // panggil sekali di setup()
void  Pendulum_Update (Pendulum_t *p , float dt);     // panggil periodik, dt dalam detik

void  Pendulum_SetMode (Pendulum_t *p , PendMode_t mode);
void  Pendulum_Stop (Pendulum_t *p);

void  Pendulum_SetAngle (Pendulum_t *p , float angle_deg);   // setpoint sudut tegak
void  Pendulum_SetPosition (Pendulum_t *p , float pos_mm);   // setpoint posisi kereta
void  Pendulum_ZeroPosition (Pendulum_t *p);                 // posisi sekarang jadi 0 mm

float Pendulum_GetAngle (const Pendulum_t *p);
float Pendulum_GetPosition (const Pendulum_t *p);
float Pendulum_GetPWM (const Pendulum_t *p);

#endif /* PENDULUM_CTRL_H */