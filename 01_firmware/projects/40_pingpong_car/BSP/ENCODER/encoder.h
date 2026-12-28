#ifndef __ENCODER_H
#define __ENCODER_H

#include "hal_data.h"
#include <stdint.h>

#define ENCODER_LEFT        (0U)    /* 左轮: 实际接 2A=P008(IRQ12), 2B=P007(IRQ28) */
#define ENCODER_RIGHT       (1U)    /* 右轮: 实际接 1A=P012(IRQ15), 1B=P009(IRQ13) */

/* 2026-12-27 实测: 电机 A/B 插头与左右轮相反, 两个编码器在各自轮前进时计数都递减, 故都取 -1 (前进 -> 计数增加) */
#define ENCODER_LEFT_SIGN   (-1)
#define ENCODER_RIGHT_SIGN  (-1)

typedef struct
{
    volatile int32_t count;
    int32_t last_count;
    int32_t speed_cps;
    uint32_t last_cycle;
} encoder_t;

extern encoder_t g_encoder_left;
extern encoder_t g_encoder_right;

fsp_err_t encoder_init(void);
void encoder_update(void);
int32_t encoder_get_count(uint8_t id);
int32_t encoder_get_speed(uint8_t id);

#endif
