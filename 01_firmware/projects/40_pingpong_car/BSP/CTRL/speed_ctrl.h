#ifndef __SPEED_CTRL_H
#define __SPEED_CTRL_H

#include <stdint.h>

/* 轮速 PI 参数, 误差单位 counts/s, 输出单位 duty % */
#define SPEED_KP            0.030f
#define SPEED_KI            0.400f
#define SPEED_INT_LIMIT     60.0f
#define SPEED_RAMP_CPS_S    2500.0f     /* 目标轮速变化斜率限幅, counts/s^2 (缓起, 减少落地打滑) */

void speed_ctrl_init(void);
void speed_ctrl_reset(void);
void speed_ctrl_set_wheel_cps(float left_cps, float right_cps);
void speed_ctrl_set_velocity(float v_mps, float w_radps);
void speed_ctrl_update(void);

#endif
