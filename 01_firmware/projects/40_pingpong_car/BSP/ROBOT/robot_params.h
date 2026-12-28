#ifndef __ROBOT_PARAMS_H
#define __ROBOT_PARAMS_H

/* Chassis calibration parameters. Verify these values before closed-loop tests. */
/* 原按 11线*48*4=2112 估算, 实测后退 10cm 只有 3~4cm, 说明实际每圈计数约 6000
   (可能为 1:120 减速比); 先按 6000 修正, 手转一轮标定后填准确值, 速度宏需按比例同调 */
#define ENC_CPR             6000.0f
#define WHEEL_RADIUS_M      0.0325f
#define WHEELBASE_M         0.135f

#define CTRL_FREQ_HZ        200U

/* Keep the car in INIT with zero velocity after boot. Set ENABLE to 0 or MS to 0 to disable. */
#define STARTUP_DELAY_ENABLE 1U
#define STARTUP_DELAY_MS     5000U

#define ROBOT_PI_F          3.14159265f

#endif
