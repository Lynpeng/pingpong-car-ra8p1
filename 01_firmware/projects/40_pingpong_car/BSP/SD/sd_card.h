/**
 ****************************************************************************************************
 * @file        sd_card.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       SD 驱动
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


#ifndef __SD_CARD_H
#define __SD_CARD_H

#include "hal_data.h"
#include "../../BSP/UART/uart.h"

extern sdmmc_device_t my_sdmmc_device;

typedef enum
{
    SDCARD_STATE_INIT              = (0 << 0),
    SDCARD_STATE_TRANSFER_COMPLETE = (1 << 1),
    SDCARD_STATE_ERASE_COMPLETE    = (1 << 2),
    SDCARD_STATE_ERASE_BUSY        = (1 << 3),
    SDCARD_STATE_CARD_PRESENT      = (1 << 4),
    SDCARD_STATE_CARD_REMOVED      = (1 << 5),
    SDCARD_STATE_TRANSFER_ERROR    = (1 << 6)
} sdcard_state_flag_t;

extern volatile sdcard_state_flag_t g_sdcard_state;

fsp_err_t sd_card_init(void);
fsp_err_t sd_card_deinit(void);

#endif
