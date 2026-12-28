/**
 ****************************************************************************************************
 * @file        rgblcd.c
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2026-03-25
 * @brief       RGBLCD驱动
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 ATK-DNRA8P1开发板
 * 在线视频:www.yuanzige.com
 * 技术论�?www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#include "rgblcd.h"
#include "lcdfont.h"
#include "../../BSP/UART/uart.h"

/* Variables to store resolution information */
uint16_t g_hz_size, g_vr_size, g_hstride;
/* Variables used for buffer usage */
uint32_t g_buffer_size;
uint8_t * g_p_single_buffer, * g_p_double_buffer;
#define RESET_VALUE             (0x00)  /* 重置值定义 */
/* Variables to store resolution information */
volatile uint8_t g_vsync_flag = RESET_FLAG;

/**
 * @brief RGBLCD初始化
 * @param 无
 * @param 无
 */
void rgblcd_init(void)
{
    /* 复位RGBLCD */
    R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_04_PIN_12, BSP_IO_LEVEL_LOW);
    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
    R_IOPORT_PinWrite(&g_ioport_ctrl, BSP_IO_PORT_04_PIN_12, BSP_IO_LEVEL_HIGH);
    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
    /* 获取RGBLCD屏幕垂直与水平大小 */
    g_hz_size = (g_display_cfg.input[0].hsize);
    g_vr_size = (g_display_cfg.input[0].vsize);
    g_hstride = (uint16_t)(g_display_cfg.input[0].hstride);
    /* 屏幕刷新缓冲区大小 */
    g_buffer_size = (uint32_t) (g_hz_size * g_vr_size * BYTES_PER_PIXEL);
    g_p_single_buffer = (uint8_t *) g_display_cfg.input[0].p_base;
    /* 双重缓冲 */
    g_p_double_buffer = g_p_single_buffer + g_buffer_size;

    /* 初始化GLCDC驱动程序 */
    R_GLCDC_Open(&g_display_ctrl, &g_display_cfg);
    /* 启动GLCDC显示输出 */
    R_GLCDC_Start(&g_display_ctrl);
    lcd_clear(WHITE);
    g_vsync_flag = RESET_FLAG;
    /* Wait for a Vsync event */
    while(!g_vsync_flag);
}

/**
 * @brief 在双缓存模式下，在后台缓冲区的指定坐标 (x, y) 绘制一个像素点。
 * @param x 像素的水平坐标 (0 ~ g_hz_size - 1)。
 * @param y 像素的垂直坐标 (0 ~ g_vr_size - 1)。
 * @param color 要绘制的颜色值 (例如 0xRRGGBB)。
 */
void lcd_draw_point(uint16_t x, uint16_t y, uint16_t color)
{
    /* 1. 参数有效性检查：防止坐标超出屏幕显示范围。 */
    if (x >= g_hz_size || y >= g_vr_size) {
        return; /* 坐标无效，直接返回 */
    }

    *(uint16_t *)((uintptr_t)g_p_single_buffer +
                  (size_t)BYTES_PER_PIXEL * ((size_t)g_hz_size * y + x))
                  = (uint16_t)color;
}

/**
 * @brief       填充指定矩形区域
 * @param       x1,y1 : 左上角坐标
 * @param       x2,y2 : 右下角坐标
 * @param       color : 填充颜色(RGB565)
 * @retval      无
 */
void lcd_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t start_x;
    uint16_t start_y;
    uint16_t end_x;
    uint16_t end_y;

    if ((x1 >= g_hz_size) || (y1 >= g_vr_size))
    {
        return;
    }

    start_x = x1;
    start_y = y1;
    end_x = (uint16_t)((x2 < g_hz_size) ? x2 : (g_hz_size - 1U));
    end_y = (uint16_t)((y2 < g_vr_size) ? y2 : (g_vr_size - 1U));

    if ((start_x > end_x) || (start_y > end_y))
    {
        return;
    }

    for (uint16_t y = start_y; y <= end_y; y++)
    {
        for (uint16_t x = start_x; x <= end_x; x++)
        {
            lcd_draw_point(x, y, color);
        }
    }
}


/**
 * @brief       在指定位置显示一个字符
 * @param       x,y  :坐标
 * @param       chr  :要显示的字符:" "--->"~"
 * @param       size :字体大小 12/16/24/32
 * @param       mode :叠加方式(1); 非叠加方式(0);
 * @param       color:字体颜色
 * @retval      无
 */
void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint16_t color)
{
    uint8_t temp, t1, t;
    uint16_t y0 = y;
    uint8_t csize = 0;
    uint8_t *pfont = 0;

    csize = (uint8_t)(size / 8 + ((size % 8) ? 1 : 0)) * (size / 2); /* 得到字体一个字符对应点阵集所占的字节数 */
    chr = (char)chr - ' ';      /* 得到偏移后的值（ASCII字库是从空格开始取模，所以-' '就是对应字符的字库） */

    switch (size)
    {
        case 12:
            pfont = (uint8_t *)asc2_1206[(uint8_t)chr];     /* 调用1206字体 */
            break;

        case 16:
            pfont = (uint8_t *)asc2_1608[(uint8_t)chr];     /* 调用1608字体 */
            break;

        case 24:
            pfont = (uint8_t *)asc2_2412[(uint8_t)chr];     /* 调用2412字体 */
            break;

        case 32:
            pfont = (uint8_t *)asc2_3216[(uint8_t)chr];     /* 调用3216字体 */
            break;

        default:
            return ;
    }

    for (t = 0; t < csize; t++)
    {
        temp = pfont[t];                                    /* 获取字符的点阵数据 */

        for (t1 = 0; t1 < 8; t1++)                          /* 一个字节8个点 */
        {
            if (temp & 0x80)                                /* 有效点,需要显示 */
            {
                lcd_draw_point(x, y, color);                /* 画点出来,要显示这个点 */
            }
            else if (mode == 0)                             /* 无效点,不显示 */
            {
                lcd_draw_point(x, y, 0xFFFF);               /* 画背景色,相当于这个点不显示(注意背景色由全局变量控制) */
            }

            temp <<= 1;                                     /* 移位, 以便获取下一个位的状态 */
            y++;

            if (y >= g_vr_size) return;                     /* 超区域了 */

            if ((y - y0) == size)                           /* 显示完一列了? */
            {
                y = y0;                                     /* y坐标复位 */
                x++;                                        /* x坐标递增 */
                
                if (x >= g_hz_size)
                {
                    return;                                 /* x坐标超区域了 */
                }

                break;
            }
        }
    }
}

/**
 * @brief 清屏
 * @param color : uint16 颜色值
 * @param 无
 */
void lcd_clear(uint16_t color)
{
    uint32_t pixels = (uint32_t)g_hstride * (uint32_t)g_vr_size;
    uint16_t *single_buf = (uint16_t *)g_p_single_buffer;
    g_vsync_flag = RESET_FLAG;
    /* Wait for a Vsync event */
    while(!g_vsync_flag);
    for (uint32_t i = 0; i < pixels; i++)
    {
        single_buf[i] = color;
    }
}

/**
 * @brief 刷新回调函数
 * @param p_args : 回调传参
 * @param 无
 */
void glcdc_vsync_isr(display_callback_args_t *p_args)
{
    if (p_args->event == DISPLAY_EVENT_LINE_DETECTION)
    {
        g_vsync_flag = SET_FLAG;
    }
}

/**
 * @brief       画直线（Bresenham 算法）
 * @param       x1,y1 : 起点坐标
 * @param       x2,y2 : 终点坐标
 * @param       color : 线的颜色（RGB565）
 * @retval      无
 */
void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t t;
    int xerr = 0, yerr = 0, delta_x, delta_y, distance;
    int incx, incy, row, col;

    delta_x = (int)x2 - (int)x1;   /* X 方向增量 */
    delta_y = (int)y2 - (int)y1;   /* Y 方向增量 */
    row = (int)x1;
    col = (int)y1;

    /* 确定 X 方向单步增量 */
    if (delta_x > 0)
    {
        incx = 1;
    }
    else if (delta_x == 0)
    {
        incx = 0;                   /* 垂直线，X 不变 */
    }
    else
    {
        incx = -1;
        delta_x = -delta_x;
    }

    /* 确定 Y 方向单步增量 */
    if (delta_y > 0)
    {
        incy = 1;
    }
    else if (delta_y == 0)
    {
        incy = 0;                   /* 水平线，Y 不变 */
    }
    else
    {
        incy = -1;
        delta_y = -delta_y;
    }

    /* 选取驱动轴（误差累积方向取较大分量） */
    distance = (delta_x > delta_y) ? delta_x : delta_y;

    for (t = 0; t <= distance + 1; t++)     /* 逐步画点 */
    {
        lcd_draw_point((uint16_t)row, (uint16_t)col, color);

        xerr += delta_x;
        yerr += delta_y;

        if (xerr > distance)
        {
            xerr -= distance;
            row  += incx;
        }

        if (yerr > distance)
        {
            yerr -= distance;
            col  += incy;
        }
    }
}

/**
 * @brief       画水平线（直接写入帧缓冲，效率高于逐点调用）
 * @param       x     : 起点 X 坐标
 * @param       y     : 起点 Y 坐标
 * @param       len   : 线长（像素数）
 * @param       color : 线的颜色（RGB565）
 * @retval      无
 */
void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color)
{
    uint16_t i;
    uint16_t ex;
    uint16_t *buf = (uint16_t *)g_p_single_buffer;

    /* 参数合法性检查 */
    if (len == 0 || x >= g_hz_size || y >= g_vr_size)
    {
        return;
    }

    /* 防止超出屏幕右边界 */
    ex = (uint16_t)((x + len - 1U < g_hz_size) ? (x + len - 1U) : (g_hz_size - 1U));

    /* 连续写入同一行的像素（利用 g_hstride 计算行偏移） */
    for (i = x; i <= ex; i++)
    {
        buf[(uint32_t)y * (uint32_t)g_hstride + (uint32_t)i] = color;
    }
}

/**
 * @brief       画矩形（空心，四条边）
 * @param       x0,y0 : 左上角坐标
 * @param       x1,y1 : 右下角坐标
 * @param       color : 矩形颜色（RGB565）
 * @retval      无
 */
void lcd_draw_rectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t color)
{
    lcd_draw_line(x0, y0, x1, y0, color);  /* 上边 */
    lcd_draw_line(x0, y0, x0, y1, color);  /* 左边 */
    lcd_draw_line(x0, y1, x1, y1, color);  /* 下边 */
    lcd_draw_line(x1, y0, x1, y1, color);  /* 右边 */
}

/**
 * @brief       画空心圆（Bresenham 算法，八方向对称）
 * @param       x0,y0 : 圆心坐标
 * @param       r     : 半径（像素）
 * @param       color : 圆的颜色（RGB565）
 * @retval      无
 */
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color)
{
    int a = 0;
    int b = (int)r;
    int di = 3 - ((int)r << 1);    /* Bresenham 初始判别值 */

    while (a <= b)
    {
        /* 利用八方向对称一次画 8 个点 */
        lcd_draw_point((uint16_t)(x0 + a), (uint16_t)(y0 - b), color);
        lcd_draw_point((uint16_t)(x0 + b), (uint16_t)(y0 - a), color);
        lcd_draw_point((uint16_t)(x0 + b), (uint16_t)(y0 + a), color);
        lcd_draw_point((uint16_t)(x0 + a), (uint16_t)(y0 + b), color);
        lcd_draw_point((uint16_t)(x0 - a), (uint16_t)(y0 + b), color);
        lcd_draw_point((uint16_t)(x0 - b), (uint16_t)(y0 + a), color);
        lcd_draw_point((uint16_t)(x0 - a), (uint16_t)(y0 - b), color);
        lcd_draw_point((uint16_t)(x0 - b), (uint16_t)(y0 - a), color);
        a++;

        /* 更新判别值，决定下一步是否递减 b */
        if (di < 0)
        {
            di += 4 * a + 6;
        }
        else
        {
            di += 10 + 4 * (a - b);
            b--;
        }
    }
}

/**
 * @brief       画实心圆（利用水平线填充，从中心向外逐行填充）
 * @param       center_x,center_y : 圆心坐标
 * @param       radius            : 半径（像素）
 * @param       color             : 填充颜色（RGB565）
 * @retval      无
 */
void lcd_fill_circle(uint16_t center_x, uint16_t center_y, uint16_t radius, uint16_t color)
{
    uint32_t i;
    uint32_t imax  = ((uint32_t)radius * 707UL) / 1000UL + 1UL;  /* 45° 处的像素索引（≈ r/√2） */
    uint32_t sqmax = (uint32_t)radius * (uint32_t)radius + (uint32_t)radius / 2UL;
    uint32_t xr    = (uint32_t)radius;

    /* 先画过圆心的水平中线 */
    lcd_draw_hline((uint16_t)(center_x - radius), center_y, 2U * radius, color);

    for (i = 1; i <= imax; i++)
    {
        /* 当前点移出圆边界，需减小 xr */
        if ((i * i + xr * xr) > sqmax)
        {
            if (xr > imax)
            {
                /* 补画尚未覆盖的外圈水平线段 */
                lcd_draw_hline((uint16_t)(center_x - i + 1U), (uint16_t)(center_y + xr), (uint16_t)(2U * (i - 1U)), color);
                lcd_draw_hline((uint16_t)(center_x - i + 1U), (uint16_t)(center_y - xr), (uint16_t)(2U * (i - 1U)), color);
            }
            xr--;
        }

        /* 从内侧（圆心方向）向两侧画水平线 */
        lcd_draw_hline((uint16_t)(center_x - xr), (uint16_t)(center_y + i), (uint16_t)(2U * xr), color);
        lcd_draw_hline((uint16_t)(center_x - xr), (uint16_t)(center_y - i), (uint16_t)(2U * xr), color);
    }
}

/**
 * @brief       计算 m 的 n 次方（内部辅助函数）
 * @param       m : 底数
 * @param       n : 指数
 * @retval      m^n 的结果
 */
static uint32_t lcd_pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1U;

    while (n--)
    {
        result *= (uint32_t)m;
    }

    return result;
}

/**
 * @brief       显示 len 位无符号整数（高位为 0 时显示空格）
 * @param       x,y   : 起始坐标
 * @param       num   : 要显示的数值（0 ~ 2^32 - 1）
 * @param       len   : 显示位数
 * @param       size  : 字体大小（12 / 16 / 24 / 32）
 * @param       color : 字体颜色（RGB565）
 * @retval      无
 */
void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint16_t color)
{
    uint8_t t;
    uint8_t temp;
    uint8_t enshow = 0;     /* 有效数字使能标志：遇到非零位后置 1 */

    for (t = 0; t < len; t++)
    {
        temp = (uint8_t)((num / lcd_pow(10, (uint8_t)(len - t - 1U))) % 10U);

        if (enshow == 0 && t < (len - 1U))      /* 尚未遇到有效数字且不是最后一位 */
        {
            if (temp == 0)
            {
                /* 用空格占位，不显示前导零 */
                lcd_show_char((uint16_t)(x + (size / 2) * t), y, ' ', size, 0, color);
                continue;
            }
            else
            {
                enshow = 1;     /* 遇到第一个非零数字，后续全部显示 */
            }
        }

        lcd_show_char((uint16_t)(x + (size / 2) * t), y, (char)(temp + '0'), size, 0, color);
    }
}

/**
 * @brief       扩展显示 len 位无符号整数（可选前导零填充）
 * @param       x,y   : 起始坐标
 * @param       num   : 要显示的数值（0 ~ 2^32 - 1）
 * @param       len   : 显示位数
 * @param       size  : 字体大小（12 / 16 / 24 / 32）
 * @param       mode  : 显示模式
 *              [7]   : 0 - 高位补空格；1 - 高位补 '0'
 *              [0]   : 0 - 非叠加（覆盖背景）；1 - 叠加（透明背景）
 * @param       color : 字体颜色（RGB565）
 * @retval      无
 */
void lcd_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint8_t mode, uint16_t color)
{
    uint8_t t;
    uint8_t temp;
    uint8_t enshow = 0;

    for (t = 0; t < len; t++)
    {
        temp = (uint8_t)((num / lcd_pow(10, (uint8_t)(len - t - 1U))) % 10U);

        if (enshow == 0 && t < (len - 1U))
        {
            if (temp == 0)
            {
                if (mode & 0x80U)       /* 高位补 '0' 模式 */
                {
                    lcd_show_char((uint16_t)(x + (size / 2) * t), y, '0', size, (uint8_t)(mode & 0x01U), color);
                }
                else                    /* 高位补空格模式 */
                {
                    lcd_show_char((uint16_t)(x + (size / 2) * t), y, ' ', size, (uint8_t)(mode & 0x01U), color);
                }
                continue;
            }
            else
            {
                enshow = 1;
            }
        }

        lcd_show_char((uint16_t)(x + (size / 2) * t), y, (char)(temp + '0'), size, (uint8_t)(mode & 0x01U), color);
    }
}

/**
 * @brief       在指定区域内显示字符串（超出宽度自动换行，超出高度截断）
 * @param       x,y          : 起始坐标
 * @param       width,height : 显示区域尺寸（像素）
 * @param       size         : 字体大小（12 / 16 / 24 / 32）
 * @param       p            : 字符串首地址（ASCII 可打印字符）
 * @param       color        : 字体颜色（RGB565）
 * @retval      无
 */
void lcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color)
{
    uint16_t x0     = x;
    uint16_t x_end  = x + width;   /* 行右边界 */
    uint16_t y_end  = y + height;  /* 区域下边界 */

    while ((*p >= ' ') && (*p <= '~'))  /* 只显示可打印 ASCII 字符 */
    {
        if (x >= x_end)             /* 超出行宽，换行 */
        {
            x  = x0;
            y += size;
        }

        if (y >= y_end)             /* 超出区域高度，停止 */
        {
            break;
        }

        lcd_show_char(x, y, *p, size, 0, color);
        x += (uint16_t)(size / 2);  /* 半宽字符步进（ASCII 字符宽 = size/2） */
        p++;
    }
}
