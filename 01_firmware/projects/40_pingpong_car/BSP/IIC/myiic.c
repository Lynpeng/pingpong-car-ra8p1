/**
 ****************************************************************************************************
 * @file        myiic.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       IIC 驱动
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

#include "myiic.h"

static volatile i2c_master_event_t g_sci_i2c_event = I2C_MASTER_EVENT_ABORTED;
static bool iic_init_flag = 0;
static fsp_err_t i2c_master_wait_event(i2c_master_event_t event);

/**
* @brief    I2C 初始化
* @param    无
* @retval   无
*/
fsp_err_t myiic_init(void)
{
    fsp_err_t err = FSP_SUCCESS;
    if (iic_init_flag)
    {
        return err;
    }
    err = R_IIC_MASTER_Open(&g_i2c_master0_ctrl, &g_i2c_master0_cfg);
    if (err == FSP_SUCCESS)
    {
        iic_init_flag = 1;
    }
    else
    {
        log_e("IIC0 open failed err=%d\r\n", (int) err);
    }
    R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MILLISECONDS);
    return err;
}


/**
 * @brief       向设备写入8位寄存器数据
 * @param       address: 8位寄存器地址
 * @param       data   : 8位寄存器数据
 * @retval      FSP_SUCCESS: 写入成功
 *              其他值: 写入失败，具体错误码请参考fsp_err_t定义
 */
fsp_err_t write_reg_8bit(uint8_t address, uint8_t data)
{
    fsp_err_t err = FSP_SUCCESS;
    uint8_t i2c_buffer[2];
    /* Prepare data for write operation */
    i2c_buffer[0] = address;
    i2c_buffer[1] = data;
    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Write(&g_i2c_master0_ctrl, i2c_buffer, 2, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_TX_COMPLETE);
    /* 调用底层I2C写函数，发送2字节数据 */
    return err;
}

/**
 * @brief       从设备读取8位寄存器数据
 * @param       address: 8位寄存器地址
 * @param       p_data : 指向存储读取数据的缓冲区指针
 * @retval      FSP_SUCCESS: 读取成功
 *              FSP_ERR_ASSERTION: 参数错误（p_data为NULL）
 */
fsp_err_t read_reg_8bit(uint8_t address, uint8_t * p_data)
{
    fsp_err_t err = FSP_SUCCESS;
    uint8_t i2c_buffer[1];

    i2c_buffer[0] = address;

    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Write(&g_i2c_master0_ctrl, i2c_buffer, 1, true);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_TX_COMPLETE);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Read(&g_i2c_master0_ctrl, p_data, 1, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_RX_COMPLETE);
    return err;
}

/**
 * @brief       从设备读取16位地址寄存器数据
 * @param       address: 16位寄存器地址（大端格式）
 * @param       p_data : 指向存储读取数据的缓冲区指针
 * @retval      FSP_SUCCESS: 读取成功
 *              FSP_ERR_ASSERTION: 参数错误（p_data为NULL）
 */
fsp_err_t read_reg_16bit(uint16_t address, uint8_t * p_data)
{
    fsp_err_t err = FSP_SUCCESS;
    uint8_t i2c_buffer[2];

    i2c_buffer[0] = (uint8_t)((address >> 8 ) & 0xFF);
    i2c_buffer[1] = (uint8_t)(address & 0xFF);

    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Write(&g_i2c_master0_ctrl, i2c_buffer, 2, true);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_TX_COMPLETE);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Read(&g_i2c_master0_ctrl, p_data, 1, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_RX_COMPLETE);
    return err;
}

/**
 * @brief       向设备写入16位地址寄存器数据
 * @param       address: 16位寄存器地址（大端格式）
 * @param       data   : 8位寄存器数据
 * @retval      FSP_SUCCESS: 写入成功
 */
fsp_err_t write_reg_16bit(uint16_t address, uint8_t data)
{
    fsp_err_t err = FSP_SUCCESS;
    uint8_t i2c_buffer[3];

    i2c_buffer[0] = (uint8_t)((address >> 8 ) & 0xFF);
    i2c_buffer[1] = (uint8_t)(address & 0xFF);
    i2c_buffer[2] = data;

    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Write(&g_i2c_master0_ctrl, i2c_buffer, 3, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_TX_COMPLETE);
    /* 调用底层I2C写函数，发送2字节数据 */
    return err;
}

/**
 * @brief       从设备读取N字节数据
 * @param       reg_addr: 寄存器地址（8位）
 * @param       p_data  : 指向存储读取数据的缓冲区指针
 * @param       length  : 要读取的数据长度（字节数）
 * @retval      FSP_SUCCESS: 读取成功
 *              FSP_ERR_ASSERTION: 参数错误
 */
fsp_err_t read_reg_nbytes(uint8_t reg_addr, uint8_t *p_data, uint16_t length)
{
    fsp_err_t err = FSP_SUCCESS;

    if (NULL == p_data || 0 == length)
    {
        return FSP_ERR_ASSERTION;
    }

    /* 先写入寄存器地址 */
    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Write(&g_i2c_master0_ctrl, &reg_addr, 1, true);
    err = i2c_master_wait_event(I2C_MASTER_EVENT_TX_COMPLETE);

    if (FSP_SUCCESS != err)
    {
        return err;
    }

    /* 然后读取数据 */
    g_sci_i2c_event = (i2c_master_event_t)0x00;
    err = R_IIC_MASTER_Read(&g_i2c_master0_ctrl, p_data, length, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = i2c_master_wait_event(I2C_MASTER_EVENT_RX_COMPLETE);

    return err;
}

/**
 * @brief       I2C主设备事件等待函数
 * @param       i2c_event: 要等待的I2C事件类型
 * @retval      FSP_SUCCESS: 成功等到指定事件
 *              FSP_ERR_ABORTED: I2C操作被中止
 *              FSP_ERR_TIMEOUT: 等待超时
 */
static fsp_err_t i2c_master_wait_event(i2c_master_event_t event)
{
    uint32_t timeout = 2000U;   /* 2000 * 10us = 20 ms */
    static bool s_error_logged = false;

    while (event != g_sci_i2c_event)
    {
        if (I2C_MASTER_EVENT_ABORTED == g_sci_i2c_event)
        {
            if (!s_error_logged)
            {
                s_error_logged = true;
                log_e("IIC0 transfer aborted (wait event=%d)\r\n", (int) event);
            }
            return FSP_ERR_ABORTED;
        }
        if (0U == --timeout)
        {
            if (!s_error_logged)
            {
                s_error_logged = true;
                log_e("IIC0 wait event=%d timeout, last event=%d\r\n", (int) event, (int) g_sci_i2c_event);
            }
            return FSP_ERR_TIMEOUT;
        }
        R_BSP_SoftwareDelay(10, BSP_DELAY_UNITS_MICROSECONDS);
    }

    return FSP_SUCCESS;
}

/**
 * @brief       IIC主设备中断回调函数
 * @param       p_args: 指向I2C回调参数结构体的指针，包含事件信息
 * @retval      无
 */
void i2c_master_callback(i2c_master_callback_args_t *p_args)
{
    if (NULL != p_args)
    {
        g_sci_i2c_event = p_args->event;
    }
}
