/**
 ****************************************************************************************************
 * @file        cam_iic.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       CAMERA IIC 驱动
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

#ifndef __CAM_IIC_H
#define __CAM_IIC_H

#include "hal_data.h"
#include "../../BSP/UART/uart.h"

#define ONE_BYTE                (0x01)
#define TWO_BYTE                (0x02)


/* 函数声明 */
fsp_err_t camera_iic_init(void);
fsp_err_t camera_write_reg_8bit(uint8_t address, uint8_t data);
fsp_err_t camera_read_reg_8bit(uint8_t address, uint8_t * p_data);
fsp_err_t camera_read_reg_16bit(uint16_t address, uint8_t * p_data);
fsp_err_t camera_write_reg_16bit(uint16_t address, uint8_t data);
fsp_err_t camera_write_reg_nbytes(uint8_t reg_addr, uint8_t *p_data, uint16_t length);
fsp_err_t camera_read_reg_nbytes(uint8_t reg_addr, uint8_t *p_data, uint16_t length);
fsp_err_t camera_read_reg_16bit_nbytes(uint16_t reg_addr, uint8_t *p_data, uint16_t length);

fsp_err_t camera_write_reg_16bit_nbytes(uint16_t reg_addr, uint8_t *p_data, uint16_t length);
#endif
