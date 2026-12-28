#include "event_log.h"
#include "../SD/sd_card.h"
#include "../../FATFS/source/ff.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define EVENT_LOG_PATH "0:/pingpong_events.csv"

static FATFS s_fs;
static FIL s_file;
static bool s_enabled;
static bool s_mounted;

static uint32_t event_log_time_ms(void)
{
    uint32_t cycles_per_ms = SystemCoreClock / 1000U;
    if (0U == cycles_per_ms)
    {
        return 0U;
    }
    return DWT->CYCCNT / cycles_per_ms;
}

static void event_log_disable(FRESULT result)
{
    /* 卡被拔出后不要再次调用 f_close，避免在控制线程里等待 SD 超时。 */
    if (s_enabled && (FR_DISK_ERR != result) && (FR_NOT_READY != result))
    {
        (void) f_close(&s_file);
    }
    s_enabled = false;
    if (s_mounted)
    {
        (void) f_unmount("0:");
    }
    s_mounted = false;
    log_w("TF event log disabled, FatFs result=%d\r\n", (int) result);
}

bool event_log_init(void)
{
    FRESULT result;
    UINT written;
    static const char header[] = "time_ms,event,value\r\n";

    s_enabled = false;
    s_mounted = false;
    memset(&s_fs, 0, sizeof(s_fs));
    memset(&s_file, 0, sizeof(s_file));

    result = f_mount(&s_fs, "0:", 1U);
    if (FR_OK != result)
    {
        log_w("TF event log unavailable, card not mounted, FatFs result=%d\r\n", (int) result);
        return false;
    }
    s_mounted = true;

    result = f_open(&s_file, EVENT_LOG_PATH, FA_WRITE | FA_OPEN_APPEND);
    if (FR_OK != result)
    {
        event_log_disable(result);
        return false;
    }
    s_enabled = true;

    if (0U == f_size(&s_file))
    {
        result = f_write(&s_file, header, (UINT) (sizeof(header) - 1U), &written);
        if ((FR_OK != result) || (written != (UINT) (sizeof(header) - 1U)))
        {
            event_log_disable((FR_OK == result) ? FR_DISK_ERR : result);
            return false;
        }
        result = f_sync(&s_file);
        if (FR_OK != result)
        {
            event_log_disable(result);
            return false;
        }
    }

    log_i("TF event log ready: %s\r\n", EVENT_LOG_PATH);
    return true;
}

bool event_log_is_enabled(void)
{
    return s_enabled;
}

void event_log_event(const char *event_name, const char *value)
{
    char line[160];
    int length;
    UINT written;
    FRESULT result;

    if (!s_enabled || (NULL == event_name) || (NULL == value))
    {
        return;
    }

    if (0U != (g_sdcard_state & SDCARD_STATE_CARD_REMOVED))
    {
        event_log_disable(FR_NOT_READY);
        return;
    }

    length = snprintf(line, sizeof(line), "%lu,%s,%s\r\n",
                      (unsigned long) event_log_time_ms(), event_name, value);
    if ((length <= 0) || ((size_t) length >= sizeof(line)))
    {
        return;
    }

    result = f_write(&s_file, line, (UINT) length, &written);
    if ((FR_OK != result) || (written != (UINT) length))
    {
        event_log_disable((FR_OK == result) ? FR_DISK_ERR : result);
        return;
    }

    result = f_sync(&s_file);
    if (FR_OK != result)
    {
        event_log_disable(result);
    }
}

void event_log_close(void)
{
    if (s_enabled)
    {
        if (0U == (g_sdcard_state & SDCARD_STATE_CARD_REMOVED))
        {
            (void) f_sync(&s_file);
            (void) f_close(&s_file);
        }
    }
    if (s_mounted)
    {
        (void) f_unmount("0:");
    }
    s_enabled = false;
    s_mounted = false;
}
