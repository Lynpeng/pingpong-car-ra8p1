/**
 ****************************************************************************************************
 * @file        sd_card.c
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

#include "sd_card.h"

volatile sdcard_state_flag_t g_sdcard_state = SDCARD_STATE_INIT;
sdmmc_device_t my_sdmmc_device = {0};

static uint8_t g_sdcard_opened = 0U;

fsp_err_t sd_card_init(void)
{
    fsp_err_t err = FSP_SUCCESS;
    sdmmc_status_t status = {0};

    if (0U == g_sdcard_opened)
    {
        err = R_SDHI_Open(&g_sdmmc0_ctrl, &g_sdmmc0_cfg);
        if (FSP_ERR_ALREADY_OPEN == err)
        {
            err = FSP_SUCCESS;
        }

        if (FSP_SUCCESS != err)
        {
            log_d("SD Card open failed: %d", (int) err);
            return err;
        }

        g_sdcard_opened = 1U;
    }

    err = R_SDHI_StatusGet(&g_sdmmc0_ctrl, &status);
    if (FSP_SUCCESS != err)
    {
        log_d("SD Card status failed: %d", (int) err);
        return err;
    }

    if (!status.card_inserted)
    {
        g_sdcard_state |= SDCARD_STATE_CARD_REMOVED;
        g_sdcard_state &= ~(SDCARD_STATE_CARD_PRESENT | SDCARD_STATE_TRANSFER_COMPLETE);
        return FSP_ERR_CARD_NOT_INSERTED;
    }

    if (status.initialized)
    {
        g_sdcard_state |= SDCARD_STATE_CARD_PRESENT;
        g_sdcard_state &= ~SDCARD_STATE_CARD_REMOVED;
        return FSP_SUCCESS;
    }

    err = R_SDHI_MediaInit(&g_sdmmc0_ctrl, &my_sdmmc_device);
    if (FSP_SUCCESS != err)
    {
        log_d("SD Card media init failed: %d", (int) err);
        return err;
    }

    g_sdcard_state |= SDCARD_STATE_CARD_PRESENT;
    g_sdcard_state &= ~(SDCARD_STATE_CARD_REMOVED | SDCARD_STATE_TRANSFER_COMPLETE | SDCARD_STATE_TRANSFER_ERROR);

    return FSP_SUCCESS;
}

fsp_err_t sd_card_deinit(void)
{
    fsp_err_t err = R_SDHI_Close(&g_sdmmc0_ctrl);
    if (FSP_SUCCESS != err)
    {
        log_d("SD Card close failed: %d", (int) err);
        return err;
    }

    g_sdcard_opened = 0U;
    g_sdcard_state = SDCARD_STATE_INIT;
    my_sdmmc_device = (sdmmc_device_t) {0};

    return FSP_SUCCESS;
}

void g_sdmmc0_callback(sdmmc_callback_args_t *p_args)
{
    if (NULL == p_args)
    {
        return;
    }

    if (p_args->event & SDMMC_EVENT_CARD_REMOVED)
    {
        g_sdcard_state |= SDCARD_STATE_CARD_REMOVED;
        g_sdcard_state &= ~(SDCARD_STATE_CARD_PRESENT | SDCARD_STATE_TRANSFER_COMPLETE);
    }

    if (p_args->event & SDMMC_EVENT_CARD_INSERTED)
    {
        g_sdcard_state |= SDCARD_STATE_CARD_PRESENT;
        g_sdcard_state &= ~SDCARD_STATE_CARD_REMOVED;
    }

    if (p_args->event & SDMMC_EVENT_TRANSFER_COMPLETE)
    {
        g_sdcard_state |= SDCARD_STATE_TRANSFER_COMPLETE;
        g_sdcard_state &= ~SDCARD_STATE_TRANSFER_ERROR;
    }

    if (p_args->event & SDMMC_EVENT_TRANSFER_ERROR)
    {
        g_sdcard_state |= SDCARD_STATE_TRANSFER_ERROR;
        g_sdcard_state &= ~SDCARD_STATE_TRANSFER_COMPLETE;
    }

    if (p_args->event & SDMMC_EVENT_ERASE_COMPLETE)
    {
        g_sdcard_state |= SDCARD_STATE_ERASE_COMPLETE;
        g_sdcard_state &= ~SDCARD_STATE_ERASE_BUSY;
    }

    if (p_args->event & SDMMC_EVENT_ERASE_BUSY)
    {
        g_sdcard_state |= SDCARD_STATE_ERASE_BUSY;
        g_sdcard_state &= ~SDCARD_STATE_ERASE_COMPLETE;
    }
}
