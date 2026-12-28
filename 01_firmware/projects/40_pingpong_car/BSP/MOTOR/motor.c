#include "motor.h"

#define PIN_AIN1    BSP_IO_PORT_11_PIN_00   /* PB00, J6-4  */
#define PIN_AIN2    BSP_IO_PORT_11_PIN_02   /* PB02, J6-6  */
#define PIN_BIN1    BSP_IO_PORT_07_PIN_05   /* P705, J6-8  */
#define PIN_BIN2    BSP_IO_PORT_07_PIN_09   /* P709, J6-10 */
#define PIN_STBY    BSP_IO_PORT_06_PIN_15   /* P615, J6-14 */

typedef struct
{
    bsp_io_port_pin_t in1;
    bsp_io_port_pin_t in2;
    gpt_instance_ctrl_t * p_ctrl;
    gpt_io_pin_t pwm_pin;
    int32_t sign;
    uint32_t period_counts;
    int32_t duty;
} motor_ch_t;

/* 实测 2026-12-27: TB6612 通道 A(PWMA/AIN, GPT10/P408) 接的是右轮, 通道 B(PWMB/BIN, GPT11/P710) 接的是左轮 */
static motor_ch_t s_ch[2] =
{
    [MOTOR_LEFT]  = { PIN_BIN1, PIN_BIN2, &g_timer_pwm_b_ctrl, GPT_IO_PIN_GTIOCB, MOTOR_LEFT_SIGN,  0U, 0 },
    [MOTOR_RIGHT] = { PIN_AIN1, PIN_AIN2, &g_timer_pwm_a_ctrl, GPT_IO_PIN_GTIOCA, MOTOR_RIGHT_SIGN, 0U, 0 },
};

static void pin_write(bsp_io_port_pin_t pin, bool high)
{
    R_IOPORT_PinWrite(&g_ioport_ctrl, pin, high ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

static int32_t clamp_cmd(int32_t v)
{
    if (v > MOTOR_CMD_MAX)
    {
        return MOTOR_CMD_MAX;
    }
    if (v < -MOTOR_CMD_MAX)
    {
        return -MOTOR_CMD_MAX;
    }
    return v;
}

static void set_motor(uint8_t id, int32_t cmd)
{
    motor_ch_t * ch = &s_ch[id];
    int32_t v = clamp_cmd(cmd) * ch->sign;
    int32_t pct = 0;

    if (v > 0)
    {
        pin_write(ch->in1, true);
        pin_write(ch->in2, false);
        pct = v / 10;
    }
    else if (v < 0)
    {
        pin_write(ch->in1, false);
        pin_write(ch->in2, true);
        pct = (-v) / 10;
    }
    else
    {
        pin_write(ch->in1, false);
        pin_write(ch->in2, false);
    }

    if (pct > 0)
    {
        if (pct < MOTOR_DUTY_MIN)
        {
            pct = MOTOR_DUTY_MIN;
        }
        if (pct > MOTOR_DUTY_MAX)
        {
            pct = MOTOR_DUTY_MAX;
        }
    }

    if (pct != ch->duty)
    {
        ch->duty = pct;
        R_GPT_DutyCycleSet(ch->p_ctrl, (ch->period_counts * (uint32_t)pct) / 100U, ch->pwm_pin);
    }
}

fsp_err_t motor_init(void)
{
    fsp_err_t err;
    timer_info_t info;

    motor_disable();

    err = R_GPT_Open(&g_timer_pwm_a_ctrl, &g_timer_pwm_a_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = R_GPT_Open(&g_timer_pwm_b_ctrl, &g_timer_pwm_b_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    R_GPT_InfoGet(&g_timer_pwm_a_ctrl, &info);
    s_ch[MOTOR_RIGHT].period_counts = info.period_counts;
    R_GPT_InfoGet(&g_timer_pwm_b_ctrl, &info);
    s_ch[MOTOR_LEFT].period_counts = info.period_counts;

    for (uint8_t i = 0; i < 2U; i++)
    {
        s_ch[i].duty = 0;
        R_GPT_DutyCycleSet(s_ch[i].p_ctrl, 0, s_ch[i].pwm_pin);
    }

    err = R_GPT_Start(&g_timer_pwm_a_ctrl);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    return R_GPT_Start(&g_timer_pwm_b_ctrl);
}

void motor_enable(void)
{
    pin_write(PIN_STBY, true);
}

void motor_disable(void)
{
    set_motor(MOTOR_LEFT, 0);
    set_motor(MOTOR_RIGHT, 0);
    pin_write(PIN_STBY, false);
}

void motor_set(int32_t left, int32_t right)
{
    set_motor(MOTOR_LEFT, left);
    set_motor(MOTOR_RIGHT, right);
}

void motor_stop(void)
{
    set_motor(MOTOR_LEFT, 0);
    set_motor(MOTOR_RIGHT, 0);
}

void motor_brake(void)
{
    for (uint8_t i = 0; i < 2U; i++)
    {
        s_ch[i].duty = 0;
        R_GPT_DutyCycleSet(s_ch[i].p_ctrl, 0, s_ch[i].pwm_pin);
        pin_write(s_ch[i].in1, true);
        pin_write(s_ch[i].in2, true);
    }
}
