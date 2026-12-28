#include "speed_ctrl.h"
#include "../ROBOT/robot_params.h"
#include "../ODOM/odometry.h"
#include "../MOTOR/motor.h"

static float s_target_l;
static float s_target_r;
static float s_tgt_l;
static float s_tgt_r;
static float s_int_l;
static float s_int_r;

static float clampf(float v, float lo, float hi)
{
    if (v < lo)
    {
        return lo;
    }
    if (v > hi)
    {
        return hi;
    }
    return v;
}

void speed_ctrl_init(void)
{
    s_target_l = 0.0f;
    s_target_r = 0.0f;
    s_tgt_l = 0.0f;
    s_tgt_r = 0.0f;
    s_int_l = 0.0f;
    s_int_r = 0.0f;
}

void speed_ctrl_reset(void)
{
    speed_ctrl_init();
    motor_stop();
}

void speed_ctrl_set_wheel_cps(float left_cps, float right_cps)
{
    s_target_l = left_cps;
    s_target_r = right_cps;
}

void speed_ctrl_set_velocity(float v_mps, float w_radps)
{
    float vl = v_mps - (w_radps * WHEELBASE_M * 0.5f);
    float vr = v_mps + (w_radps * WHEELBASE_M * 0.5f);
    float cps_per_mps = ENC_CPR / (2.0f * ROBOT_PI_F * WHEEL_RADIUS_M);

    speed_ctrl_set_wheel_cps(vl * cps_per_mps, vr * cps_per_mps);
}

static float pi_step(float tgt, float meas, float * integ, float dt)
{
    float err = tgt - meas;
    *integ = clampf(*integ + (SPEED_KI * err * dt), -SPEED_INT_LIMIT, SPEED_INT_LIMIT);
    return clampf((SPEED_KP * err) + *integ, -(float)MOTOR_DUTY_MAX, (float)MOTOR_DUTY_MAX);
}

void speed_ctrl_update(void)
{
    float dt = g_odom.dt_s;
    if (dt <= 0.0f)
    {
        return;
    }

    float step = SPEED_RAMP_CPS_S * dt;
    s_tgt_l += clampf(s_target_l - s_tgt_l, -step, step);
    s_tgt_r += clampf(s_target_r - s_tgt_r, -step, step);

    float duty_l = pi_step(s_tgt_l, g_odom.left_cps, &s_int_l, dt);
    float duty_r = pi_step(s_tgt_r, g_odom.right_cps, &s_int_r, dt);

    motor_set((int32_t)(duty_l * 10.0f), (int32_t)(duty_r * 10.0f));
}
