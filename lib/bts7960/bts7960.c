#include <stddef.h>
#include "bts7960.h"

#include "driver/ledc.h"
#include "esp_rom_sys.h"

#define PWM_MODE        LEDC_LOW_SPEED_MODE
#define PWM_TIMER       LEDC_TIMER_0
#define PWM_CH_R        LEDC_CHANNEL_0
#define PWM_CH_L        LEDC_CHANNEL_1
#define APB_CLK_HZ      80000000UL
#define RES_BITS_MIN    8
#define RES_BITS_MAX    16
#define DEAD_TIME_US    100                 /* jeda saat ganti arah */

static void pwm_write(ledc_channel_t ch, uint32_t duty)
{
    ledc_set_duty(PWM_MODE, ch, duty);
    ledc_update_duty(PWM_MODE, ch);
}

static void driver_enable(const bts7960_t *m, int on)
{
    gpio_set_level(m->en, on);          /* satu pin untuk R_EN dan L_EN */
}

esp_err_t bts7960_init(bts7960_t *m, int rpwm, int lpwm, int en,
                       uint32_t freq_hz, uint8_t res_bits)
{
    esp_err_t err;

    if (m == NULL || freq_hz == 0) return ESP_ERR_INVALID_ARG;
    if (rpwm == lpwm || rpwm == en || lpwm == en) return ESP_ERR_INVALID_ARG;
    if (res_bits < RES_BITS_MIN || res_bits > RES_BITS_MAX) return ESP_ERR_INVALID_ARG;
    /* Syarat: freq * 2^resolusi <= 80 MHz */
    if (((uint64_t)freq_hz << res_bits) > APB_CLK_HZ) return ESP_ERR_INVALID_ARG;

    m->rpwm = (gpio_num_t)rpwm;
    m->lpwm = (gpio_num_t)lpwm;
    m->en   = (gpio_num_t)en;
    m->res_bits  = res_bits;
    m->max_speed = (1UL << res_bits) - 1;
    m->speed = 0;

    /* Pin EN: LOW dulu supaya motor tidak jalan sendiri */
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << en),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    err = gpio_config(&io);
    if (err != ESP_OK) return err;
    driver_enable(m, 0);

    /* Setting PWM: 1 timer dipakai 2 channel (RPWM dan LPWM) */
    ledc_timer_config_t timer = {
        .speed_mode = PWM_MODE,
        .duty_resolution = (ledc_timer_bit_t)res_bits,
        .timer_num = PWM_TIMER,
        .freq_hz = freq_hz,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    err = ledc_timer_config(&timer);
    if (err != ESP_OK) return err;

    ledc_channel_config_t ch = {
        .gpio_num = rpwm,
        .speed_mode = PWM_MODE,
        .channel = PWM_CH_R,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = PWM_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    err = ledc_channel_config(&ch);
    if (err != ESP_OK) return err;

    ch.gpio_num = lpwm;
    ch.channel = PWM_CH_L;
    return ledc_channel_config(&ch);
}

void bts7960_kanan(bts7960_t *m, uint32_t speed)
{
    if (speed > m->max_speed) speed = m->max_speed;

    if (m->speed < 0) {                 /* sedang ke kiri: matikan sisi kiri dulu */
        pwm_write(PWM_CH_L, 0);
        esp_rom_delay_us(DEAD_TIME_US);
    }
    pwm_write(PWM_CH_L, 0);
    driver_enable(m, 1);
    pwm_write(PWM_CH_R, speed);         /* speed langsung = nilai duty */
    m->speed = (int)speed;
}

void bts7960_kiri(bts7960_t *m, uint32_t speed)
{
    if (speed > m->max_speed) speed = m->max_speed;

    if (m->speed > 0) {                 /* sedang ke kanan: matikan sisi kanan dulu */
        pwm_write(PWM_CH_R, 0);
        esp_rom_delay_us(DEAD_TIME_US);
    }
    pwm_write(PWM_CH_R, 0);
    driver_enable(m, 1);
    pwm_write(PWM_CH_L, speed);
    m->speed = -(int)speed;
}

void bts7960_set_speed(bts7960_t *m, int speed)
{
    int lim = (int)m->max_speed;
    if (speed > lim)  speed = lim;
    if (speed < -lim) speed = -lim;

    if (speed > 0)      bts7960_kanan(m, (uint32_t)speed);
    else if (speed < 0) bts7960_kiri(m, (uint32_t)(-speed));
    else                bts7960_stop(m);
}

void bts7960_set_percent(bts7960_t *m, float percent)
{
    if (percent > 100.0f)  percent = 100.0f;
    if (percent < -100.0f) percent = -100.0f;

    float mag = (percent < 0) ? -percent : percent;
    int speed = (int)(mag / 100.0f * (float)m->max_speed + 0.5f);
    bts7960_set_speed(m, (percent < 0) ? -speed : speed);
}

void bts7960_stop(bts7960_t *m)
{
    pwm_write(PWM_CH_R, 0);
    pwm_write(PWM_CH_L, 0);
    driver_enable(m, 0);                /* coast */
    m->speed = 0;
}

void bts7960_brake(bts7960_t *m)
{
    pwm_write(PWM_CH_R, 0);
    pwm_write(PWM_CH_L, 0);
    driver_enable(m, 1);                /* EN aktif + PWM 0 = rem */
    m->speed = 0;
}
