#ifndef __MOTOR_H
#define __MOTOR_H

#include "hal_data.h"
#include <stdint.h>
#include <stdbool.h>

#define MOTOR_LEFT          (0U)    /* 左轮: 实际接 TB6612 通道 B (PWMB = GPT11/P710) */
#define MOTOR_RIGHT         (1U)    /* 右轮: 实际接 TB6612 通道 A (PWMA = GPT10/P408) */

/* 2026-12-27 实测: 电机 A/B 插头与左右轮相反, 在 motor.c 的通道表里做了映射与取反.
 * 若以后把两个电机插头换回 A=左/B=右, 需同步改 motor.c 的 s_ch 表与 encoder.c 的映射 */
#define MOTOR_LEFT_SIGN     (1)
#define MOTOR_RIGHT_SIGN    (-1)

#define MOTOR_CMD_MAX       1000    /* 速度指令范围 -1000 ~ +1000, 正值为正转 */
#define MOTOR_DUTY_MIN      5       /* 起转死区, 占空比 % */
#define MOTOR_DUTY_MAX      90      /* 最大占空比 %, 保护电机与电池 */

fsp_err_t motor_init(void);
void motor_enable(void);
void motor_disable(void);
void motor_set(int32_t left, int32_t right);
void motor_stop(void);
void motor_brake(void);

#endif
