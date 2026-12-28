#include "encoder.h"

#define PIN_1A      BSP_IO_PORT_00_PIN_12   /* P012, J6-22 */
#define PIN_1B      BSP_IO_PORT_00_PIN_09   /* P009, J6-20 */
#define PIN_2A      BSP_IO_PORT_00_PIN_08   /* P008, J6-18 */
#define PIN_2B      BSP_IO_PORT_00_PIN_07   /* P007, J6-16 */

encoder_t g_encoder_left;
encoder_t g_encoder_right;

static int level(bsp_io_port_pin_t pin)
{
    bsp_io_level_t lvl = BSP_IO_LEVEL_LOW;
    R_IOPORT_PinRead(&g_ioport_ctrl, pin, &lvl);
    return (BSP_IO_LEVEL_HIGH == lvl) ? 1 : 0;
}

/* A/B 两相双沿计数, 4 倍频: A 沿 +1 条件 (A != B), B 沿 +1 条件 (A == B) */
static void enc_a_edge(volatile int32_t * count, bsp_io_port_pin_t pin_a, bsp_io_port_pin_t pin_b, int32_t sign)
{
    int a = level(pin_a);
    int b = level(pin_b);
    *count += ((a != b) ? sign : -sign);
}

static void enc_b_edge(volatile int32_t * count, bsp_io_port_pin_t pin_a, bsp_io_port_pin_t pin_b, int32_t sign)
{
    int a = level(pin_a);
    int b = level(pin_b);
    *count += ((a == b) ? sign : -sign);
}

/* 1A/1B(P012/P009) 为右轮编码器, 2A/2B(P008/P007) 为左轮编码器 (与电机通道 A/B 对应) */
void encoder_1a_cb(external_irq_callback_args_t * p_args)
{
    (void)p_args;
    enc_a_edge(&g_encoder_right.count, PIN_1A, PIN_1B, ENCODER_RIGHT_SIGN);
}

void encoder_1b_cb(external_irq_callback_args_t * p_args)
{
    (void)p_args;
    enc_b_edge(&g_encoder_right.count, PIN_1A, PIN_1B, ENCODER_RIGHT_SIGN);
}

void encoder_2a_cb(external_irq_callback_args_t * p_args)
{
    (void)p_args;
    enc_a_edge(&g_encoder_left.count, PIN_2A, PIN_2B, ENCODER_LEFT_SIGN);
}

void encoder_2b_cb(external_irq_callback_args_t * p_args)
{
    (void)p_args;
    enc_b_edge(&g_encoder_left.count, PIN_2A, PIN_2B, ENCODER_LEFT_SIGN);
}

static fsp_err_t open_enable(icu_instance_ctrl_t * p_ctrl, external_irq_cfg_t const * p_cfg)
{
    fsp_err_t err = R_ICU_ExternalIrqOpen(p_ctrl, p_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    return R_ICU_ExternalIrqEnable(p_ctrl);
}

fsp_err_t encoder_init(void)
{
    fsp_err_t err;

    g_encoder_left.count = 0;
    g_encoder_left.last_count = 0;
    g_encoder_left.speed_cps = 0;
    g_encoder_right.count = 0;
    g_encoder_right.last_count = 0;
    g_encoder_right.speed_cps = 0;

    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

    err = open_enable(&g_ext_irq_enc_1a_ctrl, &g_ext_irq_enc_1a_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = open_enable(&g_ext_irq_enc_1b_ctrl, &g_ext_irq_enc_1b_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    err = open_enable(&g_ext_irq_enc_2a_ctrl, &g_ext_irq_enc_2a_cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    return open_enable(&g_ext_irq_enc_2b_ctrl, &g_ext_irq_enc_2b_cfg);
}

static void update_one(encoder_t * enc, uint32_t now)
{
    uint32_t dc = now - enc->last_cycle;
    if (dc < (SystemCoreClock / 500U))
    {
        return;
    }
    int32_t cnt = enc->count;
    int32_t delta = cnt - enc->last_count;
    enc->speed_cps = (int32_t)(((int64_t)delta * (int64_t)SystemCoreClock) / (int64_t)dc);
    enc->last_count = cnt;
    enc->last_cycle = now;
}

void encoder_update(void)
{
    uint32_t now = DWT->CYCCNT;
    update_one(&g_encoder_left, now);
    update_one(&g_encoder_right, now);
}

int32_t encoder_get_count(uint8_t id)
{
    return (ENCODER_LEFT == id) ? g_encoder_left.count : g_encoder_right.count;
}

int32_t encoder_get_speed(uint8_t id)
{
    return (ENCODER_LEFT == id) ? g_encoder_left.speed_cps : g_encoder_right.speed_cps;
}
