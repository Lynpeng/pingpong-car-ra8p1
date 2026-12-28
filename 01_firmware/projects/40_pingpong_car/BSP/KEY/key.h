/**
 ****************************************************************************************************
 * @file        key.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       KEY驱动
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 ATK-DNRA8P1开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __KEY_H
#define __KEY_H

#include "hal_data.h"

/* 按键按下返回值 */
#define BOOT_PRES       1
#define KEY0_PRES       2
#define KEY1_PRES       3
#define KEY2_PRES       4
#define KEY3_PRES       5


/* BOOT端口读取定义 */
#define BOOT_READ()    ({ bsp_io_level_t level;                          \
                          R_IOPORT_PinRead(&g_ioport_ctrl, BSP_IO_PORT_02_PIN_01, &level); \
                          level;                                          \
                        })

/* KEY0端口读取定义 */
#define KEY0_READ()    ({ bsp_io_level_t level;                          \
                          R_IOPORT_PinRead(&g_ioport_ctrl, BSP_IO_PORT_00_PIN_03, &level); \
                          level;                                          \
                        })

/* KEY1端口读取定义 */
#define KEY1_READ()    ({ bsp_io_level_t level;                          \
                          R_IOPORT_PinRead(&g_ioport_ctrl, BSP_IO_PORT_00_PIN_05, &level); \
                          level;                                          \
                        })

/* KEY2端口读取定义 */
#define KEY2_READ()    ({ bsp_io_level_t level;                          \
                          R_IOPORT_PinRead(&g_ioport_ctrl, BSP_IO_PORT_00_PIN_10, &level); \
                          level;                                          \
                        })

/* KEY3端口读取定义 */
#define KEY3_READ()    ({ bsp_io_level_t level;                          \
                          R_IOPORT_PinRead(&g_ioport_ctrl, BSP_IO_PORT_00_PIN_11, &level); \
                          level;                                          \
                        })

/* 函数声明 */
void key_init(void);
uint8_t key_scan(uint8_t mode);
#endif
