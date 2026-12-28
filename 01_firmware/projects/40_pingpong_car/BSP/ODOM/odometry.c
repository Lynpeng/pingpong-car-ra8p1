#include "odometry.h"
#include "../ENCODER/encoder.h"

odom_t g_odom;

void odometry_reset(void)
{
    g_odom.last_cnt_l = encoder_get_count(ENCODER_LEFT);
    g_odom.last_cnt_r = encoder_get_count(ENCODER_RIGHT);
    g_odom.last_cycle = DWT->CYCCNT;
    g_odom.dt_s = 0.0f;
    g_odom.left_cps = 0.0f;
    g_odom.right_cps = 0.0f;
    g_odom.left_mps = 0.0f;
    g_odom.right_mps = 0.0f;
    g_odom.v_mps = 0.0f;
    g_odom.w_radps = 0.0f;
    g_odom.dist_l_m = 0.0f;
    g_odom.dist_r_m = 0.0f;
    g_odom.theta_rad = 0.0f;
}

void odometry_init(void)
{
    odometry_reset();
}

void odometry_update(void)
{
    uint32_t now = DWT->CYCCNT;
    uint32_t dc = now - g_odom.last_cycle;
    float dt = (float)dc / (float)SystemCoreClock;

    if (dt < 0.001f)
    {
        return;
    }

    int32_t cl = encoder_get_count(ENCODER_LEFT);
    int32_t cr = encoder_get_count(ENCODER_RIGHT);
    int32_t dl = cl - g_odom.last_cnt_l;
    int32_t dr = cr - g_odom.last_cnt_r;

    g_odom.last_cycle = now;
    g_odom.last_cnt_l = cl;
    g_odom.last_cnt_r = cr;
    g_odom.dt_s = dt;

    g_odom.left_cps = (float)dl / dt;
    g_odom.right_cps = (float)dr / dt;

    float m_per_count = (2.0f * ROBOT_PI_F * WHEEL_RADIUS_M) / ENC_CPR;
    float dsl = (float)dl * m_per_count;
    float dsr = (float)dr * m_per_count;

    g_odom.dist_l_m += dsl;
    g_odom.dist_r_m += dsr;
    g_odom.left_mps = dsl / dt;
    g_odom.right_mps = dsr / dt;
    g_odom.v_mps = (g_odom.left_mps + g_odom.right_mps) * 0.5f;
    g_odom.w_radps = (g_odom.right_mps - g_odom.left_mps) / WHEELBASE_M;
    g_odom.theta_rad += g_odom.w_radps * dt;
}
