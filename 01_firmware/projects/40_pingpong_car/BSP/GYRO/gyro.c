#include "gyro.h"
#include "../QMI8658A/qmi8658a.h"
#include "../ODOM/odometry.h"

static float s_yaw_rad;
static float s_wz_radps;
static bool s_ok;

bool gyro_init(void)
{
    float acc[3] = {0.0f, 0.0f, 0.0f};
    float gyr[3] = {0.0f, 0.0f, 0.0f};
    uint8_t ret;

    s_ok = false;
    ret = qmi8658_init();
    if (0U != ret)
    {
        /* 原理图 SDO/SA0 接 VCC3.3; 若 0x6A 无应答则换 0x6B 再试一次 */
        if (FSP_SUCCESS == R_IIC_MASTER_SlaveAddressSet(&g_i2c_master0_ctrl, 0x6BU,
                                                        I2C_MASTER_ADDR_MODE_7BIT))
        {
            log_e("qmi8658 retry at i2c addr 0x6B\r\n");
            ret = qmi8658_init();
        }
    }
    if (0U != ret)
    {
        log_e("qmi8658 init failed, ret=%u\r\n", (unsigned) ret);
        return false;
    }

    /* 驱动内部用前 MAX_CALI_COUNT(100) 次采样做零偏校准, 这里多跑一些让它完成 */
    for (uint32_t i = 0; i < 140U; i++)
    {
        qmi8658_read_xyz(acc, gyr);
    }

    s_yaw_rad = 0.0f;
    s_wz_radps = 0.0f;
    s_ok = true;
    return true;
}

void gyro_update(void)
{
    float acc[3];
    float gyr[3];

    if (!s_ok)
    {
        return;
    }
    qmi8658_read_xyz(acc, gyr);
    s_wz_radps = gyr[2] * (float)GYRO_Z_SIGN;
    s_yaw_rad += s_wz_radps * g_odom.dt_s;
}

float gyro_get_yaw_rad(void)
{
    return s_yaw_rad;
}

float gyro_get_wz_radps(void)
{
    return s_wz_radps;
}

void gyro_reset_yaw(void)
{
    s_yaw_rad = 0.0f;
}

bool gyro_is_ok(void)
{
    return s_ok;
}
