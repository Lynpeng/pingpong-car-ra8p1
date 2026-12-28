/**
 ****************************************************************************************************
 * @file        uart.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       UART驱动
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

#include "uart.h"

/* 接收缓冲, 最大USART_REC_LEN个字节. */
uint8_t g_usart_rx_buf[USART_REC_LEN];
/*  接收状态
 *  bit15，      接收完成标志
 *  bit14，      接收到0x0d
 *  bit13~0，    接收到的有效字节数目
*/
uint16_t g_usart_rx_sta = 0;
/* 串口发送完成标志 */
volatile bool uart9_tx_complete_flag = false;

/**
 * @brief   UART9串口初始化函数
 * @retval  FSP_SUCCESS: 初始化成功
 * @retval  其他值: 初始化失败，返回具体错误码
 */
fsp_err_t uart_init(void)
{
    fsp_err_t err = FSP_SUCCESS;
    err = R_SCI_B_UART_Open(&g_uart9_ctrl, &g_uart9_cfg);
    if (err != FSP_SUCCESS) {
        log_d("atk module uart init failed!\r\n");
    }
    return err;
}

/**
 * @brief   UART9串口反初始化函数
 * @retval  FSP_SUCCESS: 反初始化成功
 * @retval  其他值: 反初始化失败，返回具体错误码
 */
fsp_err_t uart_deinit(void)
{
    fsp_err_t err = FSP_SUCCESS;
    err = R_SCI_B_UART_Close(&g_uart9_ctrl);
    if (err != FSP_SUCCESS) {
        log_d("atk module uart deinit failed!\r\n");
    }
    return err;
}

/**
 * @brief       串口阻塞发送函数
 * @param       p_data: 待发送数据缓冲区
 * @param       length: 待发送数据长度
 * @retval      0: 成功  -1: 失败
 */
static int uart6_write_buffer(uint8_t *p_data, uint32_t length)
{
    if (length == 0U)
    {
        return 0;
    }

    uart9_tx_complete_flag = false;
    if (FSP_SUCCESS != R_SCI_B_UART_Write(&g_uart9_ctrl, p_data, length))
    {
        return -1;
    }

    while (uart9_tx_complete_flag == false)
    {
    }

    return 0;
}

/**
 * @brief  printf重定向到UART（兼容clang/tinystdio无stdout场景）
 * @param  format: 格式化字符串
 * @retval 格式化后的字符串长度
 */
int uart_printf(const char *format, ...)
{
    char tx_buf[256];
    va_list args;
    int len;
    uint32_t tx_len;

    va_start(args, format);
    len = vsnprintf(tx_buf, sizeof(tx_buf), format, args);
    va_end(args);

    if (len <= 0)
    {
        return len;
    }

    tx_len = (len < (int) sizeof(tx_buf)) ? (uint32_t) len : ((uint32_t) sizeof(tx_buf) - 1U);
    if (0 != uart6_write_buffer((uint8_t *) tx_buf, tx_len))
    {
        return -1;
    }

    return len;
}

/**
 * @brief   UART9中断回调函数
 * @param   p_args: 回调参数结构体指针，包含事件类型和数据
 * @retval  无
 */
void r_sci_uart9_callback(uart_callback_args_t *p_args)
{
    uint8_t Res;
    if (UART_EVENT_RX_CHAR == p_args->event)
    {
        Res = (uint8_t ) p_args->data;

        if ((g_usart_rx_sta & 0x8000) == 0)                  /* 接收未完成 */
        {
            if (g_usart_rx_sta & 0x4000)                     /* 接收到了0X0D */
            {
                if (Res != 0x0a)
                {
                    g_usart_rx_sta = 0;                      /* 接收错误,重新开始 */
                }
                else
                {
                    g_usart_rx_sta |= 0x8000;                /* 接收完成了 */
                }
            }
            else                                             /* 还没收到0X0D */
            {
                if (Res == 0x0d)
                {
                    g_usart_rx_sta |= 0x4000;
                }
                else
                {
                    g_usart_rx_buf[g_usart_rx_sta & 0X3FFF] = Res;
                    g_usart_rx_sta++;

                    if (g_usart_rx_sta > (USART_REC_LEN - 1))
                    {
                        g_usart_rx_sta = 0;                  /* 接收数据错误,重新开始接收 */
                    }
                }
            }
        }
    }
    else if (UART_EVENT_TX_COMPLETE == p_args->event)
    {
        /* 发送完成标志置位 */
        uart9_tx_complete_flag = true;
    }
}
