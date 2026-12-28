#ifndef __CHASSIS_H
#define __CHASSIS_H

#include "../MOTOR/motor.h"
#include "../ENCODER/encoder.h"

fsp_err_t chassis_init(void);

/* linear: 前进(+)/后退(-) 速度指令, range -1000 ~ +1000
 * angular: 左转(+)/右转(-) 差速指令, range -1000 ~ +1000 */
void chassis_drive(int32_t linear, int32_t angular);

/* 原地旋转: speed > 0 左转(逆时针), speed < 0 右转(顺时针) */
void chassis_spin(int32_t speed);

void chassis_stop(void);
void chassis_brake(void);

#endif
