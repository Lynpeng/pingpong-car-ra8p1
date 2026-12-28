#ifndef __ODOMETRY_H
#define __ODOMETRY_H

#include "hal_data.h"
#include "../ROBOT/robot_params.h"

typedef struct
{
    int32_t last_cnt_l;
    int32_t last_cnt_r;
    uint32_t last_cycle;
    float dt_s;
    float left_cps;
    float right_cps;
    float left_mps;
    float right_mps;
    float v_mps;
    float w_radps;
    float dist_l_m;
    float dist_r_m;
    float theta_rad;        /* 左转为正(逆时针), 累积不折返 */
} odom_t;

extern odom_t g_odom;

void odometry_init(void);
void odometry_reset(void);
void odometry_update(void);

#endif
