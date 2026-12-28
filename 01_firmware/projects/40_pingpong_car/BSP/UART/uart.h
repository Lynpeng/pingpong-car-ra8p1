/**
 ****************************************************************************************************
 * @file        uart.h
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

#ifndef __UART_H
#define __UART_H

#include "hal_data.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <string.h>

#define USART_REC_LEN       200                 /* 定义最大接收字节数 200 */
#define RXBUFFERSIZE        1                   /* 缓存大小 */

extern uint8_t  g_usart_rx_buf[USART_REC_LEN];  /* 接收缓冲,最大USART_REC_LEN个字节.末字节为换行符 */
extern uint16_t g_usart_rx_sta;                 /* 接收状态标记 */

/* 函数声明 */
fsp_err_t uart_init(void);
fsp_err_t uart_deinit(void);
int uart_printf(const char *format, ...);

/* 重定义printf使用自定义函数 */
#define printf uart_printf

/* 调试接口 */
#define log_d(fmt, ...)    printf("[D] " fmt, ##__VA_ARGS__)
#define log_i(fmt, ...)    printf("[I] " fmt, ##__VA_ARGS__)
#define log_w(fmt, ...)    printf( "[W] " fmt, ##__VA_ARGS__)
#define log_e(format, ...) printf("[ERROR] %s:%d:%s(): " format, __FILE__, __LINE__, __func__, ##__VA_ARGS__)

#endif
