#include <stdint.h>
#include <string.h>
#include "ff.h"
#include "diskio.h"
#include "../../BSP/SD/sd_card.h"
#include "../../BSP/UART/uart.h"

#define SD_CARD                     (0)
#define SD_TRANSFER_TIMEOUT_MS      (5000)

static DRESULT disk_validate_rw_args(const void *buff, LBA_t sector, UINT count)
{
    if ((NULL == buff) || (0U == count) || (sector > UINT32_MAX))
    {
        return RES_PARERR;
    }
    return RES_OK;
}

static DRESULT disk_ioctl_get_word(void *buff, WORD value)
{
    if (NULL == buff)
    {
        return RES_PARERR;
    }
    *(WORD *)buff = value;
    return RES_OK;
}

static DRESULT disk_ioctl_get_dword(void *buff, DWORD value)
{
    if (NULL == buff)
    {
        return RES_PARERR;
    }
    *(DWORD *)buff = value;
    return RES_OK;
}

static DRESULT disk_ioctl_get_lba(void *buff, LBA_t value)
{
    if (NULL == buff)
    {
        return RES_PARERR;
    }
    *(LBA_t *)buff = value;
    return RES_OK;
}

static DSTATUS sd_init_status(fsp_err_t err)
{
    if (FSP_SUCCESS == err)
    {
        return 0;
    }
    if (FSP_ERR_CARD_NOT_INSERTED == err)
    {
        return (DSTATUS)(STA_NOINIT | STA_NODISK);
    }
    return STA_NOINIT;
}

static DRESULT sd_prepare_media(void)
{
    fsp_err_t err = sd_card_init();
    if (FSP_SUCCESS == err)
    {
        return RES_OK;
    }
    if (FSP_ERR_CARD_NOT_INSERTED == err)
    {
        return RES_NOTRDY;
    }
    return RES_ERROR;
}

static DRESULT sd_wait_transfer_complete(void)
{
    uint32_t timeout = SD_TRANSFER_TIMEOUT_MS;

    while (timeout-- > 0U)
    {
        if (g_sdcard_state & SDCARD_STATE_TRANSFER_ERROR)
        {
            return RES_ERROR;
        }
        if (g_sdcard_state & SDCARD_STATE_TRANSFER_COMPLETE)
        {
            return RES_OK;
        }
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
    }
    log_d("SD transfer timeout");
    return RES_ERROR;
}

static DSTATUS sdhi_status_to_dstatus(sdmmc_ctrl_t * const p_ctrl)
{
    sdmmc_status_t status = {0};
    fsp_err_t err = R_SDHI_StatusGet(p_ctrl, &status);

    if (FSP_SUCCESS != err)
    {
        return STA_NOINIT;
    }
    if (!status.card_inserted)
    {
        return (DSTATUS)(STA_NOINIT | STA_NODISK);
    }
    if (!status.initialized)
    {
        return STA_NOINIT;
    }
    return 0;
}

static DRESULT sd_ioctl(BYTE cmd, void *buff)
{
    switch (cmd)
    {
        case CTRL_SYNC:
            return RES_OK;

        case GET_SECTOR_SIZE:
            return disk_ioctl_get_word(buff, (WORD)SDHI_MAX_BLOCK_SIZE);

        case GET_BLOCK_SIZE:
            return disk_ioctl_get_dword(buff,
                                        (DWORD)((0 == my_sdmmc_device.erase_sector_count) ?
                                                1 : my_sdmmc_device.erase_sector_count));

        case GET_SECTOR_COUNT:
            if (NULL == buff)
            {
                return RES_PARERR;
            }
            if (0 == my_sdmmc_device.sector_count)
            {
                DRESULT media_res = sd_prepare_media();
                if (RES_OK != media_res)
                {
                    return media_res;
                }
            }
            return disk_ioctl_get_lba(buff, (LBA_t)my_sdmmc_device.sector_count);

        default:
            return RES_PARERR;
    }
}

DSTATUS disk_status(BYTE pdrv)
{
    if (SD_CARD != pdrv)
    {
        return STA_NOINIT;
    }
    return sdhi_status_to_dstatus(&g_sdmmc0_ctrl);
}

DSTATUS disk_initialize(BYTE pdrv)
{
    if (SD_CARD != pdrv)
    {
        return STA_NOINIT;
    }
    return sd_init_status(sd_card_init());
}

DRESULT disk_read(BYTE pdrv, BYTE *buff, LBA_t sector, UINT count)
{
    DRESULT res = disk_validate_rw_args(buff, sector, count);
    if (RES_OK != res)
    {
        return res;
    }
    if (SD_CARD != pdrv)
    {
        return RES_PARERR;
    }

    res = sd_prepare_media();
    if (RES_OK != res)
    {
        return res;
    }

    g_sdcard_state &= ~(SDCARD_STATE_TRANSFER_COMPLETE | SDCARD_STATE_TRANSFER_ERROR);

    fsp_err_t err = R_SDHI_Read(&g_sdmmc0_ctrl, buff, (uint32_t)sector, (uint32_t)count);
    if (FSP_SUCCESS != err)
    {
        log_d("SD read start failed: %d", (int)err);
        return RES_ERROR;
    }
    return sd_wait_transfer_complete();
}

DRESULT disk_write(BYTE pdrv, const BYTE *buff, LBA_t sector, UINT count)
{
    DRESULT res = disk_validate_rw_args(buff, sector, count);
    if (RES_OK != res)
    {
        return res;
    }
    if (SD_CARD != pdrv)
    {
        return RES_PARERR;
    }

    res = sd_prepare_media();
    if (RES_OK != res)
    {
        return res;
    }

    g_sdcard_state &= ~(SDCARD_STATE_TRANSFER_COMPLETE | SDCARD_STATE_TRANSFER_ERROR);

    fsp_err_t err = R_SDHI_Write(&g_sdmmc0_ctrl, buff, (uint32_t)sector, (uint32_t)count);
    if (FSP_SUCCESS != err)
    {
        log_d("SD write start failed: %d", (int)err);
        return RES_ERROR;
    }
    return sd_wait_transfer_complete();
}

DRESULT disk_ioctl(BYTE pdrv, BYTE cmd, void *buff)
{
    if (SD_CARD != pdrv)
    {
        return RES_PARERR;
    }
    return sd_ioctl(cmd, buff);
}
