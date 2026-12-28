#ifndef __GYRO_H
#define __GYRO_H

#include "hal_data.h"
#include <stdbool.h>

/* QMI8658A 绕车体竖轴(左转/逆时针为正)的符号补偿, 实测方向相反时改为 -1 */
#define GYRO_Z_SIGN         (1)

bool gyro_init(void);
void gyro_update(void);
float gyro_get_yaw_rad(void);
float gyro_get_wz_radps(void);
void gyro_reset_yaw(void);
bool gyro_is_ok(void);

#endif
